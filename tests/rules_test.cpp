#include "../src/rules/seats.h"
#include "player.h"

TEST("a good ride pays the fare and the tip, and gets five stars") {
    Player p;
    p.accept();
    CHECK(p.isOn(Page::ToPickup) && p.driver.record.accepted.count() == 1);
    p.pickUp();
    CHECK(p.isOn(Page::OnTrip) && p.saw(Event::TripStarted) && p.saw(Event::PassengerSpoke));
    CHECK(objective(p.driver, p.world).rfind("Drive ", 0) == 0);
    const Ride ride = p.driver.ride();
    p.pass(20), p.dropOff();
    const Receipt paid = p.driver.receipt();
    CHECK(p.isOn(Page::Paid) && paid.stars == 5 && paid.total() == ride.fare + ride.surgePay + ride.tip && !paid.review.empty());
    CHECK(p.driver.record.balance == paid.total() && p.driver.record.lifetime == 1 && p.driver.shift().earned == paid.total());
    p.pass(Driver::kPaidSeconds + 1);
    CHECK(p.isOn(Page::Looking));
}

TEST("nobody gets in or out of a car that moves, and the trip only ends where it should") {
    Player p;
    p.accept(), p.pickUp();
    p.world.standing = true, p.pass(5);
    CHECK(p.isOn(Page::OnTrip) && !p.driver.isLettingOut());
    p.press(Action::EndTrip);
    CHECK(p.saw(Event::TooFar) && !p.driver.isLettingOut());
    p.goToTarget(), p.world.standing = false, p.pass(2);
    CHECK(!p.driver.isLettingOut());
    p.press(Action::EndTrip);
    CHECK(p.saw(Event::StopFirst));
    p.world.standing = true, p.pass(0.5);
    CHECK(p.driver.isLettingOut());
}

TEST("a passenger who never gets out doesn't hold up the pay") {
    Player p;
    p.accept(), p.pickUp(), p.goToTarget(), p.pass(Driver::kLeavingSeconds + 1.5);
    CHECK(p.isOn(Page::Paid));
}

TEST("without people in the world the phone starts and ends the trip") {
    Player p;
    p.accept(), p.goToTarget(), p.pass(1);
    CHECK(p.isOn(Page::AtPickup));
    p.press(Action::StartTrip);
    CHECK(p.isOn(Page::OnTrip));
    p.goToTarget(), p.pass(3);
    CHECK(p.isOn(Page::OnTrip));
    p.press(Action::EndTrip), p.pass(0.5);
    CHECK(p.isOn(Page::Paid) && p.driver.receipt().stars == 5);
}

TEST("a driver without a car or a seat is told so, and not all the time") {
    Player p;
    p.accept(), p.goToTarget(), p.world.inCar = false, p.pass(5);
    CHECK(p.isOn(Page::ToPickup) && p.times(Event::NeedsCar) == 1);
    p.world.inCar = true, p.world.freeSeats = 0, p.pass(10);
    CHECK(p.isOn(Page::ToPickup) && p.saw(Event::NeedsSeat));
    p.world.freeSeats = 1, p.pass(0.5);
    CHECK(p.isOn(Page::AtPickup));
}

TEST("nobody comes: the wait is paid, but only after it") {
    Player p;
    p.driver.chances.noShow = 1;
    p.accept(), p.goToTarget(), p.world.passenger = Seat::NotHere, p.pass(5);
    p.press(Action::NoShow);
    CHECK(p.isOn(Page::AtPickup) && p.driver.record.balance == 0);
    p.pass(Driver::kNoShowSeconds);
    CHECK(p.times(Event::PassengerNeverCame) == 1);
    p.press(Action::NoShow);
    CHECK(p.isOn(Page::Paid) && p.driver.record.balance == Driver::kNoShowFee && p.driver.record.ratings.count() == 0 && p.driver.record.lifetime == 0);
}

TEST("a late driver loses the passenger, and it isn't a cancelled ride") {
    Player p;
    p.accept(), p.pass(p.driver.secondsUntilLate(p.world) + 20);
    CHECK(p.saw(Event::PassengerWrote) && p.isOn(Page::ToPickup));
    p.pass(Driver::kGivesUpAfter);
    CHECK(p.saw(Event::PassengerCancelled) && !p.driver.hasRide() && p.driver.record.completed.count() == 0);
}

TEST("crashes cost comfort, stars and the tip, and in the end the passenger") {
    Player p;
    p.accept(), p.pickUp();
    p.driver.shake(0.3), p.pass(1);
    CHECK(!p.driver.wantsOut());
    p.pass(5), p.dropOff();
    CHECK(p.driver.receipt().stars == 4);
    Player q;
    q.accept(), q.pickUp(), q.world.standing = false, q.driver.shake(0.5), q.driver.shake(0.4), q.pass(1);
    CHECK(q.driver.wantsOut() && q.times(Event::PassengerWantsOut) == 1 && !q.driver.isLettingOut());
    q.world.standing = true, q.pass(0.5), q.world.passenger = Seat::Out, q.pass(0.5);
    CHECK(q.isOn(Page::Paid) && q.driver.receipt().isCutShort && q.driver.receipt().stars == 1 && q.driver.receipt().tip == 0);
    CHECK(q.driver.receipt().fare < q.driver.ride().fare);
}

TEST("the police, a detour and speeding are noticed") {
    Player p;
    p.accept(), p.pickUp(), p.pass(6);
    p.world.wanted = 2, p.pass(1);
    CHECK(p.driver.comfort() < 0.8 && p.driver.saidCue() == Cue::Police);
    p.world.wanted = 0, p.world.roadLeft = 1000, p.pass(6), p.world.roadLeft = 1000 + Driver::kDetour + 50, p.pass(6);
    CHECK(p.driver.saidCue() == Cue::Detour);
    const double before = p.driver.comfort();
    p.world.speed = 60, p.pass(10);
    CHECK(p.driver.saidCue() == Cue::Speeding && p.driver.comfort() < before && p.driver.comfort() > before - 0.15);
}

TEST("a dead or lost passenger ends the ride without pay") {
    Player p;
    p.accept(), p.pickUp(), p.world.passenger = Seat::Lost, p.pass(0.5);
    CHECK(p.saw(Event::PassengerLost) && p.isOn(Page::Looking) && p.driver.record.balance == 0 && p.driver.record.completed.percent() == 0);
}

TEST("driving off from the pickup goes back a step, and the wait goes on where it was") {
    Player p;
    p.accept(), p.goToTarget(), p.world.passenger = Seat::Waiting, p.pass(1);
    CHECK(p.isOn(Page::AtPickup));
    const Point there = p.world.player;
    p.world.player.x += 400, p.pass(1);
    CHECK(p.isOn(Page::ToPickup));
    p.world.player = there, p.pass(1);
    CHECK(p.isOn(Page::AtPickup) && p.times(Event::ReachedPickup) == 1);
}

TEST("declining and missing count against the acceptance, cancelling against the completion") {
    Player p;
    p.start(), p.waitForRequest(), p.press(Action::Decline);
    CHECK(p.isOn(Page::ConfirmDecline));
    p.press(Action::ReallyDecline), p.waitForRequest(), p.pass(Driver::kRequestSeconds + 1);
    CHECK(p.saw(Event::RequestExpired) && p.driver.record.accepted.count() == 2 && p.driver.record.accepted.percent() == 0);
    p.waitForRequest(), p.press(Action::Accept), p.press(Action::Cancel), p.press(Action::ReallyCancel);
    CHECK(!p.driver.hasRide() && p.driver.record.completed.percent() == 0);
}

TEST("a confirmation that lies over a request goes with it") {
    Player p;
    p.start(), p.waitForRequest(), p.press(Action::Decline), p.pass(Driver::kRequestSeconds + 1);
    CHECK(p.isOn(Page::Looking));
}

TEST("premium opens after five good trips and pays more") {
    Player p;
    p.start(Product::Premium);
    CHECK(p.isOn(Page::ChooseProduct) && p.saw(Event::PremiumLocked));
    p.driver.record.lifetime = 5;
    p.press(Action::Premium);
    CHECK(p.isOn(Page::Looking) && p.driver.product() == Product::Premium);
    CHECK(fareFor(3, Product::Premium) > fareFor(3, Product::Standard) * 3 / 2);
}

TEST("a break after this ride, and offline pays out whole dollars") {
    Player p;
    p.accept(), p.press(Action::OpenHelp), p.press(Action::PauseAfter), p.press(Action::Back);
    p.pickUp(), p.dropOff(), p.press(Action::KeepDriving);
    CHECK(p.isOn(Page::Paused));
    const int64_t earned = p.driver.record.balance;
    p.press(Action::GoOffline);
    CHECK(p.isOn(Page::Ended) && p.driver.deposited() == earned / 100 && p.driver.record.balance == earned % 100 && p.saw(Event::Deposited));
}

TEST("instant pay works once a day and takes its fee") {
    Player p;
    p.driver.record.balance = 5000;
    p.press(Action::OpenEarnings), p.press(Action::InstantPay);
    CHECK(p.driver.deposited() == 48 && p.driver.record.balance == 5000 - 4800 - 199);
    p.press(Action::InstantPay);
    CHECK(p.saw(Event::PaidOutToday));
}

TEST("nobody calls from the middle of nowhere") {
    Player p;
    p.world.player = {20000, 20000, 0};
    p.start(), p.pass(400);
    CHECK(p.isOn(Page::Looking) && p.times(Event::NobodyNear) == 1);
}

TEST("every ride is one that can be driven") {
    for (uint64_t seed = 1; seed < 400; seed++) {
        Random random(seed);
        Ride r;
        if (!makeRide(random, {kTown, static_cast<int>(seed % 24), Product::Standard, Tier::Plain, kNothingUnusual}, r)) continue;
        CHECK(kTrips.holds(r.pickup.at, r.dropoff.at) && r.pay() >= kLeastFare && r.tip >= 0 && r.comes && r.tripSeconds > 90);
        CHECK(kPickups.holds(kTown, r.pickup.at));
    }
}

TEST("nobody orders or gets out twice at the same corner within twenty rides") {
    Player p;
    p.start();
    std::vector<Point> ends;
    for (int ride = 0; ride < 60; ride++) {
        p.world.passenger = Seat::Unknown, p.world.player = kTown;
        p.waitForRequest();
        for (const Point end : {p.driver.ride().pickup.at, p.driver.ride().dropoff.at}) {
            for (size_t i = ends.size() > 40 ? ends.size() - 40 : 0; i < ends.size(); i++) CHECK(flatDistance(ends[i], end) > 100);
            ends.push_back(end);
        }
        p.press(Action::Accept), p.pickUp(), p.dropOff(), p.press(Action::KeepDriving);
    }
}

TEST("hundreds of rides in a row never get stuck") {
    for (uint64_t seed = 1; seed < 30; seed++) {
        Player p(seed);
        p.driver.chances = Chances{};
        p.start();
        for (int ride = 0; ride < 15; ride++) {
            p.world.passenger = Seat::Unknown, p.world.player = kTown;
            p.waitForRequest();
            CHECK(p.isOn(Page::Request));
            p.press(Action::Accept);
            if (p.driver.ride().comes) p.pickUp(), p.dropOff();
            else p.goToTarget(), p.world.passenger = Seat::NotHere, p.pass(Driver::kNoShowSeconds + 1), p.press(Action::NoShow);
            CHECK(p.isOn(Page::Paid));
            p.press(Action::KeepDriving);
        }
        CHECK(p.driver.record.rating() > 4 && p.driver.record.completed.percent() == 100);
    }
}

TEST("the record is written and read back, and a broken one is refused") {
    Player p;
    p.ride();
    Record read;
    CHECK(load(save(p.driver.record), read) && save(read) == save(p.driver.record));
    std::string cut = save(p.driver.record);
    cut.resize(cut.size() - 6);
    CHECK(!load(cut, read) && !load("", read) && !load("version 9\nend\n", read));
}

TEST("the levels ask for more and more") {
    Record r;
    r.lifetime = 50;
    for (int i = 0; i < 20; i++) r.ratings.add(5), r.accepted.add(1), r.completed.add(1);
    CHECK(r.tier() == Tier::Diamond && r.hasPremium() && !r.atRisk());
    for (int i = 0; i < 5; i++) r.accepted.add(0);
    CHECK(r.tier() == Tier::Gold);
    for (int i = 0; i < 40; i++) r.ratings.add(3);
    CHECK(r.tier() == Tier::Plain && r.atRisk() && !r.hasPremium());
}

TEST("a chat answers, unless nobody is there") {
    Player p;
    p.accept(), p.press(Action::OpenMessages), p.press(Action::AskWhere), p.pass(5);
    CHECK(p.driver.chat().lines().size() == 2 && !p.driver.chat().lines().back().isMine && p.saw(Event::PassengerWrote));
    p.press(Action::CallPassenger), p.pass(5);
    CHECK(p.driver.chat().lines().size() == 4);
}

TEST("the back seats are found by their doors, whatever their numbers") {
    // Two cars as the game describes them.
    std::vector<Place> plain{{0, {1.5f, 0, 0}}, {1, {-1.3f, -1.2f, 0}}, {2, {1.3f, -1.2f, 0}}, {3, {-1.8f, -0.7f, 0}}, {4, {1.8f, -0.7f, 0}}, {5, {}}};
    std::vector<Place> odd{{0, {1.4f, -0.4f, 0}}, {1, {-1.0f, -1.6f, 0}}, {2, {0, -1.2f, 0}}, {3, {-0.9f, -0.1f, 0}}, {4, {0.8f, 0, 0}}, {5, {1.3f, -1.2f, 0}}, {6, {-1.3f, -1.3f, 0}}};
    const Point right{10, 0, 0}, left{-10, 0, 0};
    CHECK(seatFor(plain, right, true) == 2 && seatFor(plain, left, true) == 1);
    CHECK(seatFor(odd, right, true) == 5 && seatFor(odd, left, true) == 6);
    CHECK(seatFor(plain, right, false) == kFrontSeat);
    plain[1].isFree = plain[2].isFree = false;
    CHECK(seatFor(plain, right, true) == kFrontSeat);
    plain[0].isFree = false;
    CHECK(!seatFor(plain, right, true) && !seatFor({}, right, true));
    CHECK(seatFor({{0, {}}, {1, {}}, {2, {}}}, right, true) == kFrontSeat);
    CHECK(isInside({1.5f, 0, 0}, {0.4f, -0.9f, 0}) && isInside({1.5f, 0, 0}, {0.4f, 0.1f, 0}) && !isInside({1.5f, 0, 0}, {0, 1.6f, 0}) && !isInside({1.5f, 0, 0}, {1.7f, -0.5f, 0}));
}

TEST("there is a choice of places in town, apart from each other and each with its curb") {
    for (int i = 0; i < kPavementCount; i++) {
        const float walk = flatDistance(kPavements[i].at, kPavements[i].curb);
        CHECK(walk > 1 && walk < 8);
        CHECK(i == 0 || kPavements[i - 1].at.x <= kPavements[i].at.x);
        for (int j = i; j-- > 0 && kPavements[i].at.x - kPavements[j].at.x < 6;) CHECK(flatDistance(kPavements[i].at, kPavements[j].at) > 5.9f);
    }
    CHECK(kPavementCount > 8000 && kAddressCount > 600 && kVenueCount > 15 && isAnyoneNear(kTown) && !isAnyoneNear({20000, 20000, 0}));
}

int main() { return runTests(); }
