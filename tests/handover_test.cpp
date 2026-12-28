// What can happen between the driver and the customers: messages, a wait at the door, a PIN, two stops and another order on the way.
#include "player.h"

namespace {
constexpr Chances kNobodyHome{0, 0, 0, 0, 0, 1, 0}, kStillInside{0, 0, 0, 0, 1, 0, 0}, kAlwaysPin{0, 0, 0, 1, 0, 0, 0}, kTwoStops{0, 1, 0, 0, 0, 0, 0},
    kAddOn{0, 0, 1, 0, 0, 0, 0}, kWritesFirst{0, 0, 0, 0, 0, 0, 1};

Player atTheDoor(Spot spot, bool inPerson, const Chances& chances) {
    Player p = atTheCounter(spot, inPerson, chances);
    p.world.bag = Bag::InHand, p.pass(1), p.goToTarget(), p.pass(1);
    CHECK(p.driver.stage() == Page::AtCustomer);
    return p;
}
std::string lastWords(const Player& p) { return p.driver.chat().lines().empty() ? "" : p.driver.chat().lines().back().words; }
bool isTake(const std::string& words, const Customer& who, Cue cue) {
    for (const char* take : kDialog[static_cast<int>(who.voice)][static_cast<int>(cue)])
        if (take && words == take) return true;
    return false;
}
bool isSpoken(const Player& p, const Customer& who, Cue cue) {
    const std::string name = std::string(who.name) + ": ";
    return p.driver.spoken().starts_with(name) && isTake(p.driver.spoken().substr(name.size()), who, cue);
}
}  // namespace

TEST("a customer who is still inside comes out when they are told") {
    Player p = atTheDoor(Spot::FrontDoor, kInPerson, kStillInside);
    const std::string customer = p.driver.offer().who().name;
    CHECK(!p.driver.isCustomerHere());
    CHECK(objective(p.driver, p.world) == "Tell " + customer + " in the Hotbox app that you're here");
    p.pass(60);
    CHECK(!p.driver.isCustomerHere());
    p.press(Action::SayHere);
    CHECK(objective(p.driver, p.world) == "Wait for " + customer);
    p.pass(6);
    CHECK(p.saw(Event::CustomerComesOut) && p.saw(Event::CustomerWrote) && p.driver.isCustomerHere());
    CHECK(objective(p.driver, p.world) == "Hand the order to " + customer);
    p.world.bag = Bag::Given, p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::Paid);
}

TEST("nobody at the door: after the wait the order is left there with a photo") {
    Player p = atTheDoor(Spot::BackDoor, kInPerson, kNobodyHome);
    p.press(Action::CallCustomer), p.pass(10);
    CHECK(lastWords(p) == "No answer." && !p.saw(Event::CustomerNeverCame));
    p.press(Action::SayHere), p.pass(11);
    CHECK(p.saw(Event::CustomerNeverCame) && !p.driver.isHandedOver() && !p.driver.isKept());
    CHECK(objective(p.driver, p.world) == "Put the order down at the back door");
    p.world.bag = Bag::AtDoor, p.press(Action::TakePhoto), p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::Paid && p.driver.record.completed.percent() == 100);
}

TEST("nobody on the corner: support pays and the food stays with the driver") {
    Player p = atTheDoor(Spot::Corner, kInPerson, kNobodyHome);
    p.press(Action::SayHere), p.pass(21);
    CHECK(p.driver.isKept());
    p.press(Action::TakePhoto);
    CHECK(!p.driver.photoTaken());
    p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::Paid && p.driver.receipt().total() == p.driver.offer().total() && p.driver.record.ratings.count() == 0);
}

TEST("where no people can stand, every customer is there") {
    Player p = atTheCounter(Spot::Corner, kInPerson, kNothingUnusual);
    Meeting meeting;
    Drop drop = p.driver.offer();
    drop.presence = Presence::Away;
    meeting.begin(drop, false);
    CHECK(meeting.isHere());
}

TEST("a PIN is said at the handover and entered on the phone") {
    Player p = atTheDoor(Spot::FrontDoor, kInPerson, kAlwaysPin);
    CHECK(p.driver.meeting().needsPin() && !p.saw(Event::CustomerSpeaks));
    p.world.bag = Bag::Given, p.pass(1);
    CHECK(std::count(p.seen.begin(), p.seen.end(), Event::CustomerSpeaks) == 1 && p.driver.spoken().find(spaced(p.driver.meeting().pin())) != std::string::npos);
    p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::PinCode);
    const auto place = [&](bool isRight) {
        for (int i = 0; i < Meeting::kPinChoices; i++)
            if ((p.driver.meeting().choices()[static_cast<size_t>(i)] == p.driver.meeting().pin()) == isRight) return static_cast<Action>(static_cast<int>(Action::EnterPin0) + i);
        return Action::Back;
    };
    p.press(place(false));
    CHECK(p.saw(Event::WrongPin) && p.driver.page() == Page::PinCode);
    p.press(place(true));
    CHECK(p.driver.page() == Page::Paid);
}

TEST("the PINs to choose from are four digits and all different") {
    Random random(9);
    for (int i = 0; i < 2000; i++) {
        Drop drop;
        drop.pin = random.between(1000, 9999);
        Meeting meeting;
        meeting.begin(drop, true), meeting.shuffle(random);
        const auto& c = meeting.choices();
        CHECK(c[0] != c[1] && c[1] != c[2] && c[0] != c[2] && std::count(c.begin(), c.end(), drop.pin) == 1);
        for (const int choice : c) CHECK(choice >= 1000 && choice <= 9999);
    }
}

TEST("the kitchen is slow: the customer who hears of it waits longer, once") {
    for (uint64_t seed = 1; seed < 200; seed++) {
        Player p(seed);
        p.start(), p.waitForOffer(), p.press(Action::Accept), p.goToTarget(), p.press(Action::ArrivedAtStore), p.pass(4);
        if (p.driver.orderReady()) continue;
        const double due = p.driver.dueAt();
        p.press(Action::SayWaiting), p.press(Action::SayWaiting);
        CHECK(p.driver.dueAt() == due + Driver::kPatience);
        return;
    }
    CHECK(false);
}

TEST("the chat keeps the last lines, and starts anew with the next customer") {
    Player p = atTheDoor(Spot::FrontDoor, kLeaveIt, kNothingUnusual);
    for (int i = 0; i < 4; i++) p.press(Action::AskWhichDoor), p.pass(5);
    CHECK(p.driver.chat().lines().size() == Chat::kLinesKept && isTake(lastWords(p), p.driver.offer().who(), Cue::FrontDoor));
    p.press(Action::TakePhoto), p.world.bag = Bag::AtDoor, p.press(Action::TakePhoto), p.press(Action::CompleteDelivery), p.press(Action::KeepDriving);
    p.waitForOffer(), p.world.bag = Bag::Unknown, p.press(Action::Accept);
    CHECK(p.driver.chat().lines().empty());
}

TEST("help and messages lie on top of each other and close one by one") {
    Player p = atTheCounter(Spot::FrontDoor, kLeaveIt);
    p.press(Action::OpenHelp), p.press(Action::OpenMessages);
    CHECK(p.driver.page() == Page::Messages);
    p.press(Action::Back);
    CHECK(p.driver.page() == Page::HelpPage);
    p.press(Action::Back);
    CHECK(p.driver.page() == Page::AtStore);
}

TEST("support cancels ruined food without a mark on the rate") {
    Player p = atTheDoor(Spot::FrontDoor, kLeaveIt, kNothingUnusual);
    p.driver.shake(0.7);
    CHECK(p.driver.isRuined());
    const int base = p.driver.offer().basePay;
    p.press(Action::Unassign), p.press(Action::ReallyUnassign);
    CHECK(p.saw(Event::SupportCancelled) && p.driver.record.completed.count() == 0 && p.driver.record.balance == base);
    Player fine = atTheDoor(Spot::FrontDoor, kLeaveIt, kNothingUnusual);
    fine.press(Action::Unassign), fine.press(Action::ReallyUnassign);
    CHECK(fine.saw(Event::Unassigned) && fine.driver.record.completed.percent() == 0 && fine.driver.record.balance == 0);
}

TEST("a break that was asked for on the way begins after the receipt") {
    Player p = atTheDoor(Spot::FrontDoor, kLeaveIt, kNothingUnusual);
    p.press(Action::PauseAfter), p.world.bag = Bag::AtDoor, p.press(Action::TakePhoto), p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::Paid);
    p.press(Action::KeepDriving);
    CHECK(p.driver.page() == Page::Paused && !p.driver.pausesAfter());
}

TEST("two stops: each customer gets their own handover, and one receipt pays for both") {
    Player p;
    for (uint64_t seed = 1; p.driver.offer().later.empty(); seed++) {
        p = Player(seed), p.driver.chances = kTwoStops;
        p.start(), p.waitForOffer();
    }
    const Offer offer = p.driver.offer();
    CHECK(offer.drops() == 2 && offer.who().name != offer.later.front().who().name);
    CHECK(flatDistance(offer.door, offer.later.front().door) >= kNearestNext && offer.total() == offer.basePay + offer.peakPay + offer.tip + offer.later.front().tip);
    p.pickUp(), p.handOver();
    CHECK(p.saw(Event::StopDone) && p.driver.stage() == Page::ToCustomer && p.driver.offer().customer == offer.later.front().customer);
    CHECK(!p.driver.photoTaken() && p.driver.record.lifetime == 1 && p.driver.record.balance == 0);
    p.handOver();
    CHECK(p.driver.page() == Page::Paid && p.driver.receipt().total() == offer.total() && p.driver.receipt().drops == 2);
    CHECK(p.driver.record.lifetime == 2 && p.driver.shift().delivered == 2 && p.driver.record.completed.count() == 2);
}

TEST("who leaves after the first of two stops is paid for that one") {
    Player p;
    for (uint64_t seed = 1; p.driver.offer().later.empty(); seed++) {
        p = Player(seed), p.driver.chances = kTwoStops;
        p.start(), p.waitForOffer();
    }
    const Offer offer = p.driver.offer();
    p.pickUp(), p.handOver(), p.press(Action::Unassign), p.press(Action::ReallyUnassign);
    CHECK(p.driver.record.balance == offer.basePay + offer.tip && p.driver.record.completed.percent() == 50);
}

namespace {
Player withAddOn() {
    Player p;
    p.driver.chances = kAddOn;
    p.start(), p.waitForOffer(), p.pickUp();
    for (int i = 0; i < 60 && !p.driver.extra(); i++) p.pass(1);
    CHECK(p.driver.extra() && p.saw(Event::AddOnArrived) && p.driver.page() == Page::AddOn && p.driver.stage() == Page::ToCustomer);
    return p;
}
}  // namespace

TEST("another order can join the route and begins after the first") {
    Player p = withAddOn();
    const int first = p.driver.offer().merchant, second = p.driver.extra()->merchant;
    const double due = p.driver.dueAt();
    p.press(Action::AddToRoute);
    CHECK(!p.driver.extra() && p.driver.next() && p.driver.page() == Page::ToCustomer && p.driver.offer().merchant == first && p.driver.dueAt() == due);
    p.handOver();
    CHECK(p.driver.page() == Page::Paid);
    p.press(Action::GoOffline);
    CHECK(p.driver.page() == Page::Paid);
    p.press(Action::KeepDriving);
    CHECK(p.saw(Event::NextOrderBegan) && p.driver.page() == Page::ToStore && p.driver.offer().merchant == second && !p.driver.next());
    CHECK(p.driver.secondsUntilLate(p.world) > 60);
}

TEST("saying no to another order, or missing it, changes nothing") {
    for (const bool isMissed : {false, true}) {
        Player p = withAddOn();
        if (isMissed) p.pass(Driver::kOfferSeconds + 1);
        else p.press(Action::SkipAddOn);
        CHECK(p.saw(Event::AddOnGone) && p.driver.page() == Page::ToCustomer && !p.driver.extra() && !p.driver.next());
        CHECK(p.driver.record.accepted.percent() == 100 && p.driver.shift().offers == 1);
        p.handOver();
        CHECK(p.driver.page() == Page::Paid);
    }
}

TEST("an order that was added can be dropped again, which counts") {
    Player p = withAddOn();
    p.press(Action::AddToRoute), p.handOver(), p.press(Action::DropNext);
    CHECK(!p.driver.next() && p.driver.page() == Page::Paid && p.driver.record.completed.percent() == 50);
    p.press(Action::GoOffline);
    CHECK(p.driver.page() == Page::Ended);
}

TEST("near a hotspot offers come sooner") {
    const auto averageWait = [](bool isNear) {
        double sum = 0;
        for (uint64_t seed = 1; seed <= 200; seed++) {
            Player p(seed);
            const Point hot = kMerchants[hotspots(kPolloDiablo, 12).front()].inside();
            p.world.player = isNear ? hot : Point{hot.x + kHotspotReach + 50, hot.y, hot.z};
            if (!isNear && isAtHotspot(p.world.player, 12)) continue;
            p.start(), p.waitForOffer();
            sum += p.world.seconds;
        }
        return sum / 200;
    };
    CHECK(averageWait(true) < averageWait(false) * 0.75);
}

TEST("the way that was measured sets the miles, the pay and the time") {
    Player p;
    p.start();
    while (!p.driver.coming()) p.pass(0.25);
    CHECK(p.driver.page() == Page::Looking);
    p.driver.measured(3), p.pass(0.25);
    CHECK(p.driver.page() == Page::Offer && p.driver.offer().miles == 3 && p.driver.offer().basePay == distancePay(3));
}

int main() { return runTests(); }

TEST("some customers write before the food is picked up") {
    Player p;
    p.driver.chances = kWritesFirst;
    p.start(), p.waitForOffer(), p.press(Action::Accept), p.pass(13);
    CHECK(p.saw(Event::CustomerWrote) && p.driver.chat().lines().size() == 1 && isTake(lastWords(p), p.driver.offer().who(), Cue::FirstText));
}

TEST("a customer asks once where the driver is when the food is about to be late") {
    Player p = atTheCounter(Spot::FrontDoor, kLeaveIt);
    p.world.bag = Bag::InHand, p.pass(1);
    p.pass(p.driver.secondsUntilLate(p.world) - Driver::kImpatientFrom - 1);
    CHECK(p.driver.chat().lines().empty());
    p.pass(60);
    CHECK(p.driver.chat().lines().size() == 1 && isTake(lastWords(p), p.driver.offer().who(), Cue::ImpatientText));
}

TEST("a customer sees a crash on the map, but no bump, and writes about it once") {
    Player p = atTheCounter(Spot::FrontDoor, kLeaveIt);
    p.world.bag = Bag::InHand, p.pass(1);
    p.driver.shake(0.1), p.pass(5);
    CHECK(p.driver.chat().lines().empty());
    p.driver.shake(0.3), p.pass(5), p.driver.shake(0.3), p.pass(5);
    CHECK(p.driver.chat().lines().size() == 1 && isTake(lastWords(p), p.driver.offer().who(), Cue::CrashText));
}

TEST("who isn't coming to the door doesn't write either") {
    Player p = atTheCounter(Spot::FrontDoor, kInPerson, {0, 0, 0, 0, 0, 1, 1});
    p.world.bag = Bag::InHand, p.pass(1), p.driver.shake(0.3), p.pass(400);
    CHECK(p.driver.chat().lines().empty());
}

TEST("a customer greets the driver, takes the bag and thanks them, once each") {
    Player p = atTheDoor(Spot::FrontDoor, kInPerson, kNothingUnusual);
    const Customer who = p.driver.offer().who();
    CHECK(!p.saw(Event::CustomerSpeaks));
    p.world.hasMetCustomer = true, p.pass(1);
    CHECK(isSpoken(p, who, Cue::Greeting));
    p.world.bag = Bag::Given, p.pass(1);
    CHECK(isSpoken(p, who, Cue::ThanksGood));
    p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::Paid && std::count(p.seen.begin(), p.seen.end(), Event::CustomerSpeaks) == 2);
}

TEST("a customer has other words for late food and for ruined food") {
    Player late = atTheDoor(Spot::FrontDoor, kInPerson, kNothingUnusual);
    late.pass(late.driver.secondsUntilLate(late.world) + 1), late.world.bag = Bag::Given, late.pass(1);
    CHECK(isSpoken(late, late.driver.offer().who(), Cue::ThanksLate));
    Player ruined = atTheDoor(Spot::FrontDoor, kInPerson, kNothingUnusual);
    ruined.driver.shake(0.8), ruined.world.bag = Bag::Given, ruined.pass(1);
    CHECK(isSpoken(ruined, ruined.driver.offer().who(), Cue::ThanksRuined));
}

TEST("with a PIN the thanks come after the right one") {
    Player p = atTheDoor(Spot::FrontDoor, kInPerson, kAlwaysPin);
    const Customer who = p.driver.offer().who();
    p.world.bag = Bag::Given, p.pass(1), p.press(Action::CompleteDelivery);
    CHECK(!isSpoken(p, who, Cue::ThanksGood));
    for (int i = 0; i < 40 && p.driver.page() == Page::PinCode; i++) p.press(Action::EnterPin0);
    CHECK(p.driver.page() == Page::Paid && isSpoken(p, who, Cue::ThanksGood));
}

TEST("every voice has fitting words for every occasion") {
    const auto isPlain = [](const std::string& words) { return std::all_of(words.begin(), words.end(), [](char c) { return c >= ' ' && c <= '~'; }); };
    for (const auto& voice : kDialog) {
        for (size_t cue = 0; cue < std::size(voice); cue++) {
            CHECK(voice[cue][0] && voice[cue][1]);
            for (const char* take : voice[cue]) {
                if (!take) continue;
                const std::string words = take;
                CHECK(isPlain(words) && words.size() <= (cue < static_cast<size_t>(Cue::Greeting) ? 46 : 70));
                CHECK((words.find(kPinMark) != std::string::npos) == (cue == static_cast<size_t>(Cue::Pin)));
            }
        }
    }
    for (const Instruction& note : kInstructions) CHECK(isPlain(note.text) && std::string(note.text).size() <= 56);
}
