// What can happen between the driver and the customers: messages, a wait at the door, two stops and another order on the way.
#include "player.h"

namespace {
constexpr Chances kNobodyHome{0, 0, 0, 1, 0, 0, 0}, kTwoStops{0, 1, 0, 0, 0, 0, 0}, kAddOn{0, 0, 1, 0, 0, 0, 0}, kWritesFirst{0, 0, 0, 0, 1, 0, 0},
    kThanksYou{0, 0, 0, 0, 0, 1, 0}, kMinds{0, 0, 0, 0, 0, 0, 1};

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
bool isFrom(const std::string& words, const Customer& who, Cue cue) {
    const std::string name = std::string(who.name) + ": ";
    return words.starts_with(name) && isTake(words.substr(name.size()), who, cue);
}
}  // namespace

TEST("who wants to be met is there before the driver") {
    Player p = atTheCounter(Spot::FrontDoor, kInPerson);
    p.world.bag = Bag::InHand, p.pass(1);
    CHECK(p.driver.stage() == Page::ToCustomer && p.driver.isCustomerHere());
    p.goToTarget(), p.pass(1);
    CHECK(objective(p.driver, p.world) == "Hand the order to " + std::string(p.driver.offer().who().name));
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

TEST("a customer sees on the map that the driver took a wrong turn, and says so once") {
    Player p = atTheCounter(Spot::FrontDoor, kLeaveIt);
    p.world.bag = Bag::InHand, p.pass(1);
    for (const float left : {900.f, 700.f, 800.f, 0.f}) p.world.roadLeft = left, p.pass(5);
    CHECK(p.driver.chat().lines().empty());
    for (const float left : {980.f, 1100.f, 600.f, 1000.f}) p.world.roadLeft = left, p.pass(5);
    CHECK(p.driver.chat().lines().size() == 1 && isTake(lastWords(p), p.driver.offer().who(), Cue::WrongTurnText));
}

TEST("who isn't coming to the door doesn't write either") {
    Player p = atTheCounter(Spot::FrontDoor, kInPerson, {0, 0, 0, 1, 1, 0, 0});
    p.world.bag = Bag::InHand, p.pass(1), p.world.roadLeft = 100, p.pass(1), p.world.roadLeft = 900, p.pass(400);
    CHECK(p.driver.chat().lines().empty());
}

TEST("a customer whose food was left at the door may write that they got it") {
    Player p = atTheDoor(Spot::FrontDoor, kLeaveIt, kThanksYou);
    const Customer who = p.driver.offer().who();
    p.world.bag = Bag::AtDoor, p.press(Action::TakePhoto), p.press(Action::CompleteDelivery);
    CHECK(p.driver.page() == Page::Paid && !p.saw(Event::CustomerThanks));
    p.pass(10);
    CHECK(std::count(p.seen.begin(), p.seen.end(), Event::CustomerThanks) == 1 && isFrom(p.driver.thanks(), who, Cue::ThanksGood));
}

TEST("a customer has other words for late food and for ruined food, and none for food they took themselves") {
    const auto thanksFor = [](Player& p) {
        p.world.bag = Bag::AtDoor, p.press(Action::TakePhoto), p.press(Action::CompleteDelivery), p.pass(10);
        return p.driver.thanks();
    };
    Player late = atTheDoor(Spot::BackDoor, kLeaveIt, kThanksYou);
    const Customer first = late.driver.offer().who();
    late.pass(late.driver.secondsUntilLate(late.world) + 1);
    CHECK(isFrom(thanksFor(late), first, Cue::ThanksLate));
    Player ruined = atTheDoor(Spot::BackDoor, kLeaveIt, kThanksYou);
    const Customer second = ruined.driver.offer().who();
    ruined.driver.shake(0.8);
    CHECK(isFrom(thanksFor(ruined), second, Cue::ThanksRuined));
    Player inPerson = atTheDoor(Spot::FrontDoor, kInPerson, kThanksYou);
    inPerson.world.bag = Bag::Given, inPerson.press(Action::CompleteDelivery), inPerson.pass(10);
    CHECK(inPerson.driver.page() == Page::Paid && !inPerson.saw(Event::CustomerThanks));
}

TEST("every voice has fitting words for every occasion") {
    const auto isPlain = [](const std::string& words) { return std::all_of(words.begin(), words.end(), [](char c) { return c >= ' ' && c <= '~'; }); };
    for (const auto& voice : kDialog) {
        for (const auto& takes : voice) {
            CHECK(takes[0] && takes[1]);
            for (const char* take : takes) {
                if (!take) continue;
                const std::string words = take;
                CHECK(isPlain(words) && words.size() <= 46);
            }
        }
    }
    for (const Instruction& note : kInstructions) CHECK(isPlain(note.text) && std::string(note.text).size() <= 56);
}

namespace {
// Leaves the order AHEAD metres before the door and ASIDE metres beside it.
Player leftAt(float ahead, float aside, int deliveriesSoFar) {
    Player p = atTheDoor(Spot::FrontDoor, kLeaveIt, kMinds);
    p.driver.record.lifetime = deliveriesSoFar;
    const Drop& to = p.driver.offer();
    p.world.bagAt = {to.doorway.x - std::sin(to.facing) * ahead + std::cos(to.facing) * aside, to.doorway.y + std::cos(to.facing) * ahead + std::sin(to.facing) * aside, to.doorway.z};
    p.world.bag = Bag::AtDoor;
    return p;
}
void complete(Player& p) { p.press(Action::TakePhoto), p.press(Action::CompleteDelivery), p.pass(10); }
bool isOneOf(const auto& reviews, const std::string& words) {
    return std::any_of(std::begin(reviews), std::end(reviews), [&](const char* review) { return words == std::string("\"") + review + "\""; });
}
}  // namespace

TEST("beside the door is the place to leave an order") {
    for (const auto& [ahead, aside] : {std::pair{0.f, 1.f}, {0.3f, -0.9f}, {1.4f, 0.f}}) CHECK(leftAt(ahead, aside, 9).driver.placement(leftAt(ahead, aside, 9).world) == Placement::Good);
    Player p = leftAt(0, 1, 9);
    complete(p);
    CHECK(!p.saw(Event::CustomerThanks) && p.driver.receipt().stars >= 4);
}

TEST("a bag the door hits and a bag far off cost a star and a word") {
    for (const auto& [ahead, cue] : {std::pair{0.3f, Cue::BagInTheWay}, {5.f, Cue::BagTooFar}}) {
        Player p = leftAt(ahead, 0, 9);
        CHECK(objective(p.driver, p.world) == "Take a photo of the order with the Hotbox app");
        complete(p);
        CHECK(p.saw(Event::CustomerThanks) && isFrom(p.driver.thanks(), p.driver.offer().who(), cue));
        CHECK(p.driver.receipt().stars <= 4 && (cue == Cue::BagInTheWay ? isOneOf(kBlockedReviews, p.driver.receipt().review) : isOneOf(kFarReviews, p.driver.receipt().review)));
    }
}

TEST("the app tells a new driver where the bag stands badly") {
    const Player blocks = leftAt(0.3f, 0, 0), far = leftAt(5, 0, Driver::kHintedDeliveries - 1);
    CHECK(objective(blocks.driver, blocks.world) == "Move the order aside so the door can open");
    CHECK(objective(far.driver, far.world) == "Bring the order closer to the door");
}

TEST("a review speaks of what went wrong and of nothing else") {
    for (int stars = 1; stars <= 5; stars++)
        for (const auto& [late, damaged] : {std::pair{false, false}, {true, false}, {false, true}, {true, true}}) {
            const bool canBe = stars == 5 ? !late && !damaged : stars == 4 ? !(late && damaged) : stars == 1 ? late && damaged : late || (damaged && stars == 2);
            const auto fits = [&, late = late, damaged = damaged](const Review& review) { return review.suits(stars, late, damaged); };
            CHECK(!canBe || std::any_of(std::begin(kReviews), std::end(kReviews), fits));
            for (const Review& review : kReviews) CHECK(!fits(review) || ((late || !review.isLate) && (damaged || !review.isDamaged)));
        }
}
