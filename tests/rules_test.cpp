#include "../src/objective.h"
#include "../src/rules/driver.h"
#include "../src/rules/welcome.h"
#include "check.h"

using namespace hotbox;

namespace {
const Point kPolloDiablo{-1626, -497, 4};

struct Player {
    Driver driver{7};
    World world;
    std::vector<Event> seen;

    explicit Player(uint64_t seed = 7) : driver(seed) { world.player = kPolloDiablo; }
    void press(Action a) { driver.press(a, world), collect(); }
    void pass(double seconds) {
        for (double end = world.seconds + seconds; world.seconds < end;) world.seconds += 0.25, driver.tick(world), collect();
    }
    void collect() {
        for (Event e : driver.takeEvents()) seen.push_back(e);
    }
    bool saw(Event e) const { return std::find(seen.begin(), seen.end(), e) != seen.end(); }
    void start(Mode mode = Mode::ByOffer) { press(Action::GoOnline), press(mode == Mode::ByOffer ? Action::ByOffer : Action::ByTime); }
    void waitForOffer() {
        for (int i = 0; i < 400 && driver.page() != Page::Offer; i++) pass(0.5);
    }
    void goToTarget() { driver.target(world.player); }
    void pickUp() {
        press(Action::Accept), goToTarget(), press(Action::ArrivedAtStore), pass(30), press(Action::ConfirmPickup);
    }
    void handOver() {
        goToTarget(), press(Action::ArrivedAtCustomer), press(Action::TakePhoto), press(Action::CompleteDelivery);
    }
};
}  // namespace

TEST("a courier is welcome on the doorstep until they had time to leave") {
    const Point door{100, 100, 0}, porch{101, 101, 0}, street{140, 100, 0};
    Welcome welcome;
    CHECK(!welcome.step({false, true, false, porch, 0}, door));
    CHECK(!welcome.step({true, true, false, street, 1}, door));
    CHECK(welcome.step({true, true, false, porch, 10}, door));
    CHECK(welcome.step({true, true, false, porch, 200}, door));
    CHECK(welcome.step({false, true, false, porch, 230}, {}) && welcome.door().x == door.x);
    CHECK(!welcome.step({false, true, false, porch, 270}, {}));
}

TEST("a courier who left, drove off or fought is not welcome back without an order") {
    const Point door{100, 100, 0}, porch{101, 101, 0}, street{140, 100, 0};
    for (const Welcome::Moment end : {Welcome::Moment{false, true, false, street, 11}, {false, false, false, porch, 11}, {false, true, true, porch, 11}}) {
        Welcome welcome;
        CHECK(welcome.step({true, true, false, porch, 10}, door));
        CHECK(!welcome.step(end, {}));
        CHECK(!welcome.step({false, true, false, porch, 12}, {}));
    }
}

TEST("a delivery from start to deposit") {
    Player p;
    p.start();
    CHECK(p.driver.page() == Page::Looking);
    p.waitForOffer();
    CHECK(p.driver.page() == Page::Offer);
    p.pickUp();
    CHECK(p.driver.page() == Page::ToCustomer);
    p.handOver();
    CHECK(p.driver.page() == Page::Paid);
    const int total = p.driver.receipt().total();
    CHECK(total == p.driver.offer().total());
    CHECK(p.driver.record.balance == total);
    p.press(Action::GoOffline);
    CHECK(p.driver.page() == Page::Ended);
    CHECK(p.driver.deposited() == total / 100);
    CHECK(p.driver.record.balance == total % 100);
    CHECK(p.saw(Event::Deposited) && p.saw(Event::WentOffline));
}

TEST("an offer nobody answers counts as declined") {
    Player p;
    p.start(), p.waitForOffer(), p.pass(Driver::kOfferSeconds + 1);
    CHECK(p.saw(Event::OfferExpired));
    CHECK(p.driver.record.accepted.percent() == 0);
    CHECK(p.driver.page() == Page::Looking);
}

TEST("declining asks first, and the offer keeps running meanwhile") {
    Player p;
    p.start(), p.waitForOffer(), p.press(Action::Decline);
    CHECK(p.driver.page() == Page::ConfirmDecline);
    p.press(Action::KeepOffer);
    CHECK(p.driver.page() == Page::Offer);
    p.press(Action::Decline), p.pass(Driver::kOfferSeconds + 1);
    CHECK(p.driver.page() == Page::Looking);
}

TEST("the second refusal ends Earn by Time") {
    Player p;
    p.start(Mode::ByTime), p.waitForOffer(), p.press(Action::Decline), p.press(Action::ReallyDecline);
    CHECK(p.driver.page() == Page::Looking);
    p.waitForOffer(), p.press(Action::Decline), p.press(Action::ReallyDecline);
    CHECK(p.saw(Event::RemovedFromByTime));
    CHECK(p.driver.page() == Page::Ended);
}

TEST("arriving takes being there") {
    Player p;
    p.start(), p.waitForOffer(), p.press(Action::Accept);
    p.world.player = {9000, 9000, 0};
    p.press(Action::ArrivedAtStore);
    CHECK(p.driver.page() == Page::ToStore && p.saw(Event::TooFar));
}

TEST("food is picked up and handed over on foot") {
    Player p;
    p.start(), p.waitForOffer(), p.press(Action::Accept), p.goToTarget(), p.press(Action::ArrivedAtStore), p.pass(30);
    p.world.onFoot = false, p.press(Action::ConfirmPickup);
    CHECK(p.driver.page() == Page::AtStore && p.saw(Event::NotOnFoot));
    p.world.onFoot = true, p.press(Action::ConfirmPickup), p.goToTarget(), p.press(Action::ArrivedAtCustomer);
    p.world.onFoot = false, p.press(Action::TakePhoto), p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::AtCustomer);
    p.world.onFoot = true, p.press(Action::TakePhoto), p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::Paid);
}

TEST("an order that is still cooking cannot be picked up") {
    Player p;
    p.start(), p.waitForOffer(), p.press(Action::Accept), p.goToTarget(), p.press(Action::ArrivedAtStore), p.press(Action::ConfirmPickup);
    CHECK(p.saw(Event::StillCooking) && p.driver.page() == Page::AtStore);
}

TEST("leaving it at the door takes a photo") {
    for (uint64_t seed = 1; seed < 60; seed++) {
        Player p(seed);
        p.start(), p.waitForOffer(), p.pickUp(), p.goToTarget(), p.press(Action::ArrivedAtCustomer), p.press(Action::CompleteDelivery);
        const bool atDoor = p.driver.offer().note().handoff == Handoff::LeaveAtDoor;
        CHECK(p.saw(Event::PhotoFirst) == atDoor);
        CHECK((p.driver.page() == Page::Paid) == !atDoor);
    }
}

TEST("late and shaken food costs stars") {
    Player late;
    late.start(), late.waitForOffer(), late.pickUp(), late.pass(late.driver.offer().secondsAllowed + 200), late.handOver();
    CHECK(late.driver.receipt().stars <= 2);
    CHECK(!late.driver.receipt().onTime && late.driver.record.onTime.percent() == 0);
    Player wrecked;
    wrecked.start(), wrecked.waitForOffer(), wrecked.pickUp(), wrecked.driver.shake(0.9), wrecked.handOver();
    CHECK(wrecked.driver.receipt().stars <= 2 && wrecked.driver.receipt().onTime);
}

TEST("shaking an order that is not on board does nothing") {
    Player p;
    p.start(), p.waitForOffer(), p.press(Action::Accept), p.driver.shake(1);
    CHECK(p.driver.condition() == 1);
}

TEST("unassigning lowers the completion rate and not the acceptance rate") {
    Player p;
    p.start(), p.waitForOffer(), p.press(Action::Accept), p.press(Action::Unassign), p.press(Action::ReallyUnassign);
    CHECK(p.driver.page() == Page::Looking);
    CHECK(p.driver.record.completed.percent() == 0 && p.driver.record.accepted.percent() == 100);
}

TEST("a shift cannot end with an order on board") {
    Player p;
    p.start(), p.waitForOffer(), p.press(Action::Accept), p.press(Action::GoOffline);
    CHECK(p.driver.page() == Page::ToStore);
}

TEST("pausing stops the offers") {
    Player p;
    p.start(), p.press(Action::Pause), p.pass(300);
    CHECK(p.driver.page() == Page::Paused);
    p.press(Action::Resume), p.waitForOffer();
    CHECK(p.driver.page() == Page::Offer);
}

TEST("Fast Pay costs its fee and works once a day") {
    Player p;
    p.driver.record.earn(2000);
    p.press(Action::OpenEarnings), p.press(Action::FastPay);
    CHECK(p.driver.deposited() == 18 && p.driver.record.balance == 1);
    p.driver.record.earn(2000), p.press(Action::FastPay);
    CHECK(p.saw(Event::PaidOutToday) && p.driver.record.balance == 2001);
}

TEST("Fast Pay with next to nothing takes nothing") {
    Player p;
    p.driver.record.earn(250), p.press(Action::OpenEarnings), p.press(Action::FastPay);
    CHECK(p.saw(Event::NothingToPayOut) && p.driver.record.balance == 250);
}

TEST("far from every restaurant it says so once") {
    Player p;
    p.world.player = {50000, 50000, 0};
    p.start(), p.pass(400);
    CHECK(std::count(p.seen.begin(), p.seen.end(), Event::NoStoresNear) == 1);
    CHECK(p.driver.page() == Page::Looking);
}

TEST("every restaurant has doors to deliver to and fair offers") {
    Random random(3);
    for (const Merchant& merchant : kMerchants) {
        CHECK(!doorsNear(merchant.at).empty());
        for (int i = 0; i < 200; i++) {
            Offer offer;
            CHECK(makeOffer(random, merchant.at, i % 24, Mode::ByOffer, offer));
            CHECK(offer.guaranteed() >= 225 && offer.guaranteed() <= offer.total() && offer.total() < 6000);
            CHECK(offer.mayBeHigher() == (offer.guaranteed() < offer.total()));
            CHECK(!offer.dishes.empty() && offer.dishes.size() <= 4);
            CHECK(offer.miles < 7 && offer.secondsAllowed > 90);
        }
    }
}

TEST("the menus are in the order of the foods") {
    for (int i = 0; i < static_cast<int>(sizeof(kMenus) / sizeof(kMenus[0])); i++) CHECK(static_cast<int>(kMenus[i].food) == i);
}

TEST("rates count the last hundred") {
    LastHundred rate;
    for (int i = 0; i < 100; i++) rate.add(0);
    for (int i = 0; i < 50; i++) rate.add(1);
    CHECK(rate.count() == 100 && rate.percent() == 50);
}

TEST("levels follow the rates") {
    Record r;
    CHECK(r.tier() == Tier::Plain);
    r.lifetime = 50;
    CHECK(r.tier() == Tier::RedHot);
    for (int i = 0; i < 100; i++) r.accepted.add(i % 4 != 0), r.completed.add(1), r.onTime.add(1);
    CHECK(r.tier() == Tier::Warm);
}

TEST("the week starts anew and the balance stays") {
    Record r;
    r.startOfDay(3), r.earn(500), r.startOfDay(6);
    CHECK(r.week == 500);
    r.startOfDay(7);
    CHECK(r.week == 0 && r.balance == 500 && r.earned == 500);
}

TEST("a saved record comes back, a damaged one does not") {
    Record r;
    r.lifetime = 12, r.earn(1234), r.ratings.add(4), r.ratings.add(5), r.accepted.add(0), r.lastFastPayDay = 9;
    const std::string text = save(r);
    Record back;
    CHECK(load(text, back));
    CHECK(save(back) == text);
    Record kept;
    kept.lifetime = 3;
    CHECK(!load(text.substr(0, text.size() / 2), kept) && !load("", kept) && kept.lifetime == 3);
}

TEST("reaching the marker is arriving, and the line on screen says what comes next") {
    Player p;
    CHECK(objective(p.driver, p.world).empty());
    p.start(), p.waitForOffer();
    CHECK(objective(p.driver, p.world).empty());
    p.press(Action::Accept);
    const std::string store = p.driver.offer().shop().name, customer = p.driver.offer().who().name;
    CHECK(objective(p.driver, p.world) == "Go to " + store + " and pick up the order");
    p.goToTarget(), p.world.player.x += Driver::kMarkerReach + 5, p.pass(1);
    CHECK(p.driver.stage() == Page::ToStore);
    p.world.onFoot = false, p.goToTarget(), p.pass(0.25);
    CHECK(p.driver.stage() == Page::AtStore);
    CHECK(objective(p.driver, p.world) == "Wait for the kitchen at " + store);
    p.pass(30);
    CHECK(objective(p.driver, p.world) == "Get out and pick up the order");
    p.world.onFoot = true;
    CHECK(objective(p.driver, p.world) == "Confirm the pickup on your phone");
    p.world.player.x += 60, p.press(Action::ConfirmPickup);
    CHECK(objective(p.driver, p.world) == (p.driver.offer().onCorner() ? "Meet " + customer + " on the corner" : "Take the order to " + customer));
    p.goToTarget(), p.pass(0.25);
    CHECK(p.driver.stage() == Page::AtCustomer);
    if (p.driver.offer().note().handoff == Handoff::LeaveAtDoor) {
        CHECK(objective(p.driver, p.world) == "Take a photo of the order with the Hotbox app");
        p.press(Action::TakePhoto);
        CHECK(objective(p.driver, p.world) == "Complete the delivery on your phone");
    } else {
        CHECK(objective(p.driver, p.world) == "Complete the delivery on your phone");
    }
    p.press(Action::CompleteDelivery);
    CHECK(objective(p.driver, p.world).empty());
}

namespace {
// Goes online until an order comes with WANTED as its way of handing over, and takes it to the restaurant.
Player atTheTable(Handoff wanted) {
    for (uint64_t seed = 1;; seed++) {
        Player p(seed);
        p.start(), p.waitForOffer();
        if (p.driver.page() != Page::Offer || p.driver.offer().note().handoff != wanted) continue;
        p.press(Action::Accept), p.goToTarget(), p.pass(40);
        return p;
    }
}
}  // namespace

TEST("the order is picked up by taking the bag") {
    Player p = atTheTable(Handoff::LeaveAtDoor);
    p.world.bag = Bag::Waiting;
    CHECK(p.driver.stage() == Page::AtStore && p.driver.orderReady());
    CHECK(objective(p.driver, p.world) == "Pick up the order");
    p.press(Action::ConfirmPickup);
    CHECK(p.saw(Event::TakeBagFirst) && p.driver.stage() == Page::AtStore);
    p.world.bag = Bag::InHand, p.pass(1);
    CHECK(p.saw(Event::PickedUp) && p.driver.stage() == Page::ToCustomer);
}

TEST("an order for the door is left there before the photo") {
    Player p = atTheTable(Handoff::LeaveAtDoor);
    p.world.bag = Bag::InHand, p.pass(1), p.goToTarget(), p.pass(1);
    CHECK(p.driver.stage() == Page::AtCustomer);
    CHECK(objective(p.driver, p.world) == "Put the order down at the front door");
    p.press(Action::TakePhoto);
    CHECK(p.saw(Event::PutBagDownFirst) && !p.driver.photoTaken());
    p.world.bag = Bag::InTrunk;
    CHECK(objective(p.driver, p.world) == "Get the order out of the trunk");
    p.world.bag = Bag::OnGround, p.press(Action::TakePhoto);
    CHECK(!p.driver.photoTaken());
    p.world.bag = Bag::AtDoor, p.press(Action::TakePhoto);
    CHECK(p.driver.photoTaken());
    p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::Paid);
}

TEST("a customer on the corner gets the bag in their hands") {
    Player p = atTheTable(Handoff::MeetOutside);
    CHECK(p.driver.offer().onCorner());
    p.world.bag = Bag::InHand, p.pass(1);
    CHECK(objective(p.driver, p.world).find("on the corner") != std::string::npos);
    p.goToTarget(), p.pass(1);
    p.press(Action::CompleteDelivery);
    CHECK(p.saw(Event::HandBagFirst) && p.driver.stage() == Page::AtCustomer);
    p.world.bag = Bag::Given, p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::Paid);
}

TEST("every restaurant delivers to front doors, and corners are only for people who are out") {
    for (const Merchant& shop : kMerchants) CHECK(!doorsNear(shop.at).empty());
    Random random(3);
    int corners = 0, doors = 0;
    for (int i = 0; i < 400; i++) {
        Offer offer;
        if (!makeOffer(random, kPolloDiablo, 12, Mode::ByOffer, offer)) continue;
        const bool isCorner = std::any_of(std::begin(kCorners), std::end(kCorners), [&](Point c) { return flatDistance(c, offer.door) < 0.1f; });
        CHECK(isCorner == offer.onCorner());
        (isCorner ? corners : doors)++;
    }
    CHECK(corners > 60 && doors > 200);
}

int main() { return runTests(); }
