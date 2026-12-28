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

    explicit Player(uint64_t seed = 7) : driver(seed) { world.player = kPolloDiablo, driver.chances = kNothingUnusual; }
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
        press(Action::Accept), goToTarget(), press(Action::ArrivedAtStore), press(Action::AskStaff), pass(30), press(Action::ConfirmPickup);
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

TEST("the second refusal ends Earn by Time, and the shift goes on by offer") {
    Player p;
    p.start(Mode::ByTime), p.waitForOffer(), p.press(Action::Decline), p.press(Action::ReallyDecline);
    CHECK(p.driver.page() == Page::Looking && p.driver.isLastRefusal(p.world));
    p.waitForOffer(), p.press(Action::Decline), p.press(Action::ReallyDecline);
    CHECK(p.saw(Event::RemovedFromByTime));
    CHECK(p.driver.page() == Page::Looking && p.driver.mode() == Mode::ByOffer && !p.driver.isLastRefusal(p.world));
}

TEST("Earn by Time forgives a refusal after an hour of work") {
    Player p;
    p.start(Mode::ByTime), p.waitForOffer(), p.press(Action::Decline), p.press(Action::ReallyDecline);
    p.world.seconds += Driver::kPaidHour, p.waitForOffer(), p.press(Action::Decline), p.press(Action::ReallyDecline);
    CHECK(!p.saw(Event::RemovedFromByTime) && p.driver.page() == Page::Looking);
}

TEST("Earn by Time pays for the time it took, not for the estimate") {
    const auto paidAfter = [](double seconds) {
        Player p;
        p.start(Mode::ByTime), p.waitForOffer(), p.press(Action::Accept), p.goToTarget(), p.pass(30), p.press(Action::ConfirmPickup);
        p.world.seconds += seconds, p.goToTarget(), p.pass(1), p.press(Action::TakePhoto), p.press(Action::CompleteDelivery);
        CHECK(p.driver.page() == Page::Paid);
        return p.driver.receipt().basePay;
    };
    CHECK(paidAfter(60) > 0 && paidAfter(60) < paidAfter(150) && paidAfter(5000) == paidAfter(9000));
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
        const bool atDoor = !p.driver.isHandedOver();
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
        CHECK(!placesNear(merchant.inside(), Spot::FrontDoor).empty());
        for (int i = 0; i < 200; i++) {
            Offer offer;
            CHECK(makeOffer(random, merchant.inside(), i % 24, Mode::ByOffer, offer));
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

TEST("Earn by Time adds the peak pay of the hour to its rate") {
    const auto receiptAt = [](int hour) {
        Player p;
        p.world.hour = hour;
        p.start(Mode::ByTime), p.waitForOffer(), p.pickUp(), p.pass(100), p.handOver();
        CHECK(p.driver.page() == Page::Paid);
        return p.driver.receipt();
    };
    const Receipt quiet = receiptAt(3), dinner = receiptAt(18);
    CHECK(quiet.peakPay == 0 && quiet.basePay == timePay(kHourlyCents, quiet.minutes));
    CHECK(dinner.peakPay == timePay(250, dinner.minutes) && dinner.peakPay > 0);
}

TEST("a tip can still grow after the delivery") {
    Player p;
    p.driver.chances.lateTip = 1;
    p.start(), p.waitForOffer(), p.pickUp(), p.handOver();
    const int64_t before = p.driver.record.balance;
    p.pass(210);
    CHECK(p.saw(Event::TipAdded) && p.driver.lastTip().cents >= 100);
    CHECK(p.driver.record.balance == before + p.driver.lastTip().cents && p.driver.shift().earned == p.driver.record.balance);
}

TEST("the last days are kept with their work, seven at most") {
    Player p;
    for (int day = 1; day <= 9; day++) {
        p.world.day = day, p.world.weekday = day % 7;
        p.start(), p.waitForOffer(), p.pickUp(), p.handOver(), p.press(Action::GoOffline), p.press(Action::CloseSummary);
    }
    const std::vector<Workday>& days = p.driver.record.days;
    CHECK(days.size() == Record::kDaysKept && days.front().day == 3 && days.back().day == 9 && days.back().weekday == 2);
    for (const Workday& day : days) CHECK(day.deliveries == 1 && day.earned > 0 && day.activeSeconds > 0 && day.onlineSeconds > day.activeSeconds);
    Record back;
    CHECK(load(save(p.driver.record), back) && back.days.size() == days.size() && back.days.back().earned == days.back().earned);
}

TEST("the reminder speaks up as the rush begins, to who isn't working") {
    Player p;
    p.world.hour = 10, p.pass(1), p.world.hour = 11, p.pass(1);
    CHECK(!p.saw(Event::RushBegan));
    p.press(Action::RemindOfRush), p.world.hour = 15, p.pass(1), p.world.hour = 17, p.pass(1);
    CHECK(std::count(p.seen.begin(), p.seen.end(), Event::RushBegan) == 1);
    p.world.hour = 22, p.pass(1), p.start(), p.world.hour = 11, p.pass(1);
    CHECK(std::count(p.seen.begin(), p.seen.end(), Event::RushBegan) == 1);
}

TEST("a high level brings better offers") {
    const auto average = [](Tier tier) {
        Random random(5);
        double sum = 0;
        int priority = 0;
        for (int i = 0; i < 2000; i++) {
            Offer offer;
            CHECK(makeOfferFor(tier, random, kPolloDiablo, 12, Mode::ByOffer, offer));
            sum += offer.total() / (offer.miles + 1.0), priority += offer.isPriority;
        }
        CHECK((priority > 0) == (tier != Tier::Plain));
        return sum / 2000;
    };
    CHECK(average(Tier::RedHot) > average(Tier::Plain) * 1.1);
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
    p.press(Action::AskStaff);
    CHECK(objective(p.driver, p.world) == "Confirm the pickup on your phone");
    p.world.player.x += 60, p.press(Action::ConfirmPickup);
    CHECK(objective(p.driver, p.world) == tripTo(p.driver.offer()) && tripTo(p.driver.offer()).find(customer) != std::string::npos);
    p.goToTarget(), p.pass(0.25);
    CHECK(p.driver.stage() == Page::AtCustomer);
    if (!p.driver.isHandedOver()) {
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
// Goes online until an order comes that is as WANTED, and takes it to the restaurant.
template <typename Wanted>
Player atTheStore(Wanted wanted) {
    for (uint64_t seed = 1;; seed++) {
        Player p(seed);
        p.start(), p.waitForOffer();
        if (p.driver.page() != Page::Offer || !wanted(p.driver.offer())) continue;
        p.press(Action::Accept), p.goToTarget(), p.pass(40);
        return p;
    }
}
Player atTheCounter(Spot spot, bool inPerson) {
    return atTheStore([=](const Offer& o) { return o.note().spot == spot && o.note().inPerson == inPerson && !o.askStaff; });
}
}  // namespace

TEST("the order is picked up by taking the bag") {
    Player p = atTheCounter(Spot::FrontDoor, kLeaveIt);
    p.world.bag = Bag::Waiting;
    CHECK(p.driver.stage() == Page::AtStore && p.driver.orderReady());
    CHECK(objective(p.driver, p.world) == "Pick up the order at the counter");
    p.press(Action::ConfirmPickup);
    CHECK(p.saw(Event::TakeBagFirst) && p.driver.stage() == Page::AtStore);
    p.world.bag = Bag::InHand, p.pass(1);
    CHECK(p.saw(Event::PickedUp) && p.driver.stage() == Page::ToCustomer);
}

TEST("the staff keep some orders until they are asked") {
    Player p = atTheStore([](const Offer& o) { return o.askStaff; });
    p.world.bag = Bag::Waiting;
    CHECK(p.driver.orderReady() && p.driver.mustAsk(p.world) && !p.driver.isHandedOut());
    CHECK(objective(p.driver, p.world) == std::string("Ask the staff for ") + p.driver.offer().who().name + "'s order");
    p.press(Action::ConfirmPickup);
    CHECK(p.saw(Event::AskStaffFirst) && p.driver.stage() == Page::AtStore);
    p.press(Action::AskStaff);
    CHECK(p.saw(Event::StaffBringIt) && p.driver.isHandedOut());
    CHECK(objective(p.driver, p.world) == "Take the order from the staff");
    p.world.bag = Bag::InHand, p.pass(1);
    CHECK(p.driver.stage() == Page::ToCustomer);
}

TEST("staff asked too early take the name and bring the order once it is cooked") {
    for (uint64_t seed = 1; seed < 200; seed++) {
        Player p(seed);
        p.start(), p.waitForOffer();
        if (!p.driver.offer().askStaff) continue;
        p.press(Action::Accept), p.goToTarget(), p.press(Action::ArrivedAtStore), p.press(Action::AskStaff);
        CHECK(p.saw(Event::StaffTookName) && !p.saw(Event::StaffBringIt) && !p.driver.mustAsk(p.world) && !p.driver.isHandedOut());
        p.pass(30);
        CHECK(p.saw(Event::StaffBringIt) && p.driver.isHandedOut());
        return;
    }
    CHECK(false);
}

// An accepted order of a shop with a drive-through, with the driver in a car at its speaker.
static Player atTheSpeaker(bool isKeptByStaff) {
    for (uint64_t seed = 1; seed < 500; seed++) {
        Player p(seed);
        p.world.player = std::find_if(std::begin(kMerchants), std::end(kMerchants), [](const Merchant& m) { return m.hasWindow(); })->inside();
        p.start(), p.waitForOffer();
        if (!p.driver.offer().shop().hasWindow() || p.driver.offer().askStaff != isKeptByStaff) continue;
        p.press(Action::Accept);
        p.world.onFoot = false, p.world.inCar = true;
        p.driver.placeTarget(p.driver.offer().shop().speaker), p.goToTarget(), p.pass(0.25);
        return p;
    }
    CHECK(false);
    return Player{};
}

TEST("at the drive-through every order is asked for at the speaker and collected at the window") {
    for (const bool isKeptByStaff : {false, true}) {
        Player p = atTheSpeaker(isKeptByStaff);
        const std::string order = std::string(p.driver.offer().who().name) + "'s order";
        CHECK(p.driver.stage() == Page::AtStore && p.driver.mustAsk(p.world));
        CHECK(objective(p.driver, p.world) == "Ask for " + order + " at the drive-thru speaker");
        p.pass(30);
        CHECK(!p.driver.isBroughtToWindow(p.world));
        p.press(Action::AskStaff);
        CHECK(p.driver.isBroughtToWindow(p.world));
        CHECK(objective(p.driver, p.world) == "Go to the drive-thru window to collect " + order);
        p.world.player = p.driver.offer().shop().lane(), p.world.bag = Bag::Waiting, p.pass(1);
        CHECK(objective(p.driver, p.world) == "Take " + order);
        p.world.bag = Bag::InHand, p.pass(1);
        CHECK(p.saw(Event::PickedUp) && !p.saw(Event::NotOnFoot) && p.driver.stage() == Page::ToCustomer);
    }
}

TEST("an order still cooking is waited for at the window") {
    Player p = atTheSpeaker(true);
    p.press(Action::AskStaff);
    CHECK(p.saw(Event::StaffTookName) && !p.driver.isBroughtToWindow(p.world));
    p.world.player = p.driver.offer().shop().lane();
    CHECK(objective(p.driver, p.world) == std::string("Wait for the kitchen at ") + p.driver.offer().shop().name);
}

TEST("who asked at the speaker may still walk in") {
    Player p = atTheSpeaker(true);
    p.press(Action::AskStaff), p.pass(30);
    p.world.onFoot = true, p.world.inCar = false, p.world.bag = Bag::Waiting;
    CHECK(p.driver.isHandedOut() && !p.driver.mustAsk(p.world) && !p.driver.isBroughtToWindow(p.world));
    CHECK(objective(p.driver, p.world) == "Take the order from the staff");
}

TEST("customers stand before the counter, cars before the window") {
    for (const Merchant& shop : kMerchants) {
        CHECK(std::fabs(flatDistance(shop.counter.staff, shop.inside()) - Merchant::kCustomerStands) < 0.01f);
        CHECK(shop.hasWindow() == (shop.speaker.x != 0));
        if (!shop.hasWindow()) continue;
        CHECK(flatDistance(shop.lane(), shop.inside()) < 30);
        const float apart = flatDistance(shop.lane(), shop.speaker);
        CHECK(apart > Merchant::kAtWindow && apart < 35);
    }
    const Station east{{10, 20, 3}, 4.712389f};
    CHECK(flatDistance(east.ahead(2, 1), {12, 19, 3}) < 0.01f);
}

TEST("an order for the door is left there before the photo") {
    Player p = atTheCounter(Spot::FrontDoor, kLeaveIt);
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
    Player p = atTheCounter(Spot::Corner, kInPerson);
    CHECK(p.driver.offer().onCorner());
    p.world.bag = Bag::InHand, p.pass(1);
    CHECK(objective(p.driver, p.world).find("on the corner") != std::string::npos);
    p.goToTarget(), p.pass(1);
    p.press(Action::CompleteDelivery);
    CHECK(p.saw(Event::HandBagFirst) && p.driver.stage() == Page::AtCustomer);
    p.world.bag = Bag::Given, p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::Paid);
}

TEST("the words on screen name the place the customer asked for") {
    for (const auto& [spot, words] : {std::pair{Spot::BackDoor, "at the back door"}, {Spot::FrontDoor, "at the front door"}}) {
        Player p = atTheCounter(spot, kLeaveIt);
        p.world.bag = Bag::InHand, p.pass(1), p.goToTarget(), p.pass(1);
        CHECK(objective(p.driver, p.world) == std::string("Put the order down ") + words);
    }
}

TEST("orders go to the place their note asks for") {
    Random random(3);
    int seen[std::size(kSpots)] = {}, asked = 0;
    for (int i = 0; i < 1000; i++) {
        Offer offer;
        if (!makeOffer(random, kMerchants[i % kMerchantCount].inside(), 12, Mode::ByOffer, offer)) continue;
        const std::vector<Address> places = placesNear(offer.store, offer.note().spot);
        CHECK(std::any_of(places.begin(), places.end(), [&](const Address& a) { return flatDistance(a.at, offer.door) < 0.1f; }));
        seen[static_cast<int>(offer.note().spot)]++;
        asked += offer.askStaff;
    }
    for (const int count : seen) CHECK(count > 60);
    CHECK(asked > 350 && asked < 650);
}

int main() { return runTests(); }
