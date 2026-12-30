// The little map: roads are drawn evenly and to scale, and the right ways are looked up at the right time.
#include "../src/view.h"
#include "player.h"

namespace {
// Answers every question with a way that has a bend.
void answerAll(RoadBook& book, const std::vector<RoadBook::Ask>& asks) {
    for (const RoadBook::Ask& ask : asks) book.answer(ask.leg, {ask.from, {ask.to.x, ask.from.y, 0}, ask.to});
}
View look(const Player& p, const RoadBook& book) {
    Surroundings around;
    around.roads = &book;
    return paint(p.driver, p.world, around);
}
bool isOnMap(Pixel p) { return p.x > 0 && p.x < 864 && p.y > 0 && p.y < 500; }
}  // namespace

TEST("points along a road are the same way apart") {
    const Road bend{{0, 0, 0}, {30, 0, 0}, {30, 5, 0}, {30, 60, 0}};
    const Road points = evenly(bend, 10);
    CHECK(points.size() == 10 && points.front().x == 0 && points.back().y == 60);
    CHECK(std::fabs(points[3].x - 30) < 0.01f && std::fabs(points[6].y - 30) < 0.01f);
    CHECK(evenly({{1, 1, 0}, {1, 1, 0}}, 5).size() == 1 && evenly({}, 5).empty());
}

TEST("north is up, and everything fits") {
    Bounds bounds;
    bounds.add({{100, 100, 0}, {1100, 400, 0}});
    const Projection on(bounds, {80, 60, 784, 400});
    const Pixel west = on.at({100, 100, 0}), east = on.at({1100, 400, 0});
    CHECK(std::fabs(west.x - 80) < 0.1f && std::fabs(east.x - 784) < 0.1f && east.y < west.y && isOnMap(west) && isOnMap(east));
}

TEST("a request is measured on real roads before it is shown, and drawn from the driver by the pickup to the drop-off") {
    Player p;
    RoadBook book;
    p.start();
    while (!p.driver.coming()) p.pass(0.25);
    const std::vector<RoadBook::Ask> asks = book.update(p.driver, p.world);
    CHECK(asks.size() == 2 && !book.milesOf(p.driver));
    answerAll(book, asks);
    const float bends = lengthOf(book.road(Leg::ToPickup)) + lengthOf(book.road(Leg::ToDropoff));
    CHECK(std::fabs(book.milesOf(p.driver)->first + book.milesOf(p.driver)->second - bends / kMetresPerMile) < 0.001f);
    CHECK(book.update(p.driver, p.world).size() == kStreets);
    p.driver.measured(book.milesOf(p.driver)->first, book.milesOf(p.driver)->second), p.pass(0.25);
    CHECK(p.driver.page() == Page::Request && book.update(p.driver, p.world).empty());
    View v = look(p, book);
    CHECK(v.on(pages::Switch::Map));
    for (const pages::Place place : {pages::Place::Driver, pages::Place::Pickup, pages::Place::Dropoff, pages::Place::ToPickup0, pages::Place::ToDropoff0}) CHECK(isOnMap(v.place(place)));
    CHECK(!isOnMap(v.place(pages::Place::Area1)) && !isOnMap(v.place(pages::Place::Area0)));
}

TEST("on the way the road behind the driver goes, and a wrong turn asks for a new one after a while") {
    Player p;
    RoadBook book;
    p.start(), p.waitForRequest(), p.press(Action::Accept);
    p.world.player = {p.driver.ride().pickup.at.x + 900, p.driver.ride().pickup.at.y + 700, 0};
    answerAll(book, book.update(p.driver, p.world)), answerAll(book, book.update(p.driver, p.world));
    CHECK(isOnMap(look(p, book).place(pages::Place::ToPickup0)));
    p.world.player.x -= 600;
    CHECK(book.update(p.driver, p.world).empty());
    View v = look(p, book);
    CHECK(!isOnMap(v.place(pages::Place::ToPickup0)) && isOnMap(v.place(pages::Place::ToPickup0, pages::kToPickupCount - 1)) && isOnMap(v.place(pages::Place::Driver)));
    p.world.player.y += 500;
    CHECK(book.update(p.driver, p.world).empty());
    p.world.seconds += 10;
    const std::vector<RoadBook::Ask> again = book.update(p.driver, p.world);
    CHECK(again.size() == 1 && again.front().leg == Leg::ToPickup && flatDistance(again.front().from, p.world.player) < 1);
}

TEST("the way left to the drop-off is measured along the road") {
    Player p;
    RoadBook book;
    p.accept(), p.pickUp();
    CHECK(p.driver.stage() == Page::OnTrip && book.metresLeft(p.driver, p.world) == 0);
    answerAll(book, book.update(p.driver, p.world));
    const Point curb = p.driver.ride().dropoff.curb;
    const float all = std::fabs(p.world.player.x - curb.x) + std::fabs(p.world.player.y - curb.y);
    CHECK(std::fabs(book.metresLeft(p.driver, p.world) - all) < 1);
    p.world.player = {curb.x, p.world.player.y, 0};
    CHECK(std::fabs(book.metresLeft(p.driver, p.world) - std::fabs(p.world.player.y - curb.y)) < 1);
}

TEST("a game that knows no roads gets straight lines and the estimate") {
    Player p;
    RoadBook book;
    p.start();
    while (!p.driver.coming()) p.pass(0.25);
    for (const RoadBook::Ask& ask : book.update(p.driver, p.world)) book.answer(ask.leg, {});
    CHECK(!book.milesOf(p.driver) && book.road(Leg::ToPickup).size() == 2);
    const float estimate = p.driver.coming()->miles;
    p.pass(3);
    CHECK(p.driver.page() == Page::Request && p.driver.ride().miles == estimate && isOnMap(look(p, book).place(pages::Place::Dropoff)));
}

TEST("without a ride the map leads to the nearest busy area") {
    Player p;
    RoadBook book;
    const std::vector<RoadBook::Ask> asks = book.update(p.driver, p.world);
    const int nearest = busyAreas(p.world.player, p.world.hour).front();
    CHECK(asks.size() == 1 && flatDistance(asks.front().to, kVenues[nearest].at) < 1);
    answerAll(book, asks);
    View v = look(p, book);
    CHECK(isOnMap(v.place(pages::Place::Area0)) && isOnMap(v.place(pages::Place::Driver)) && !isOnMap(v.place(pages::Place::Pickup)));
    CHECK(v.text(pages::Text::AreaName) == kVenues[nearest].name);
}

int main() { return runTests(); }
