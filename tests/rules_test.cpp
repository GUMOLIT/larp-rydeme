#include "../src/rules/driver.h"
#include "check.h"

using namespace hotbox;

namespace {
const Point kWigwam{-1626, -497, 4};

struct Player {
    Driver driver{7};
    World world;
    std::vector<Event> seen;

    explicit Player(uint64_t seed = 7) : driver(seed) { world.player = kWigwam; }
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

int main() { return runTests(); }
