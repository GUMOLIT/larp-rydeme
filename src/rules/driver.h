#pragma once
#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "chat.h"
#include "meeting.h"
#include "offer.h"
#include "placement.h"
#include "record.h"
#include "steps.h"

namespace hotbox {

class Driver {
public:
    static constexpr double kOfferSeconds = 45;
    static constexpr float kStoreReach = 45, kDoorReach = 30;
    static constexpr float kMarkerReach = 9;  // who stands on the marker has arrived
    static constexpr int kFastPayFee = 199;
    static constexpr int kHintedDeliveries = 5;
    static constexpr double kPaidHour = 1200;  // seconds of play that Earn by Time pays as an hour
    static constexpr double kPatience = 45;    // that a customer has when they hear that the kitchen is slow
    static constexpr double kRuined = 0.4;     // food in a condition below this is no use to anyone
    static constexpr double kMeasureSeconds = 2;
    static constexpr double kImpatientFrom = 30;  // seconds before the food is late
    static constexpr float kDetour = 250;         // metres in the wrong direction until a customer notices on the map

    explicit Driver(uint64_t seed) : random_(seed) {}

    Record record;
    double waitFactor = 1;  // of the time between offers
    Chances chances;

    Page page() const { return overlays_.empty() ? stage_ : overlays_.back(); }
    // Where the order is, whatever question a page asks on top of it.
    Page stage() const { return stage_; }
    bool online() const { return stage_ != Page::Home && stage_ != Page::ChooseMode && stage_ != Page::Ended; }
    bool hasOrder() const {
        return stage_ == Page::ToStore || stage_ == Page::AtStore || stage_ == Page::ToCustomer || stage_ == Page::AtCustomer;
    }
    bool hasFood() const { return stage_ == Page::ToCustomer || stage_ == Page::AtCustomer; }
    Mode mode() const { return mode_; }
    const Offer& offer() const { return offer_; }
    // The one that waits for an answer: a first order, or another one for the way.
    const Offer& asked() const { return extra_ ? *extra_ : offer_; }
    const Offer* extra() const { return extra_ ? &*extra_ : nullptr; }
    const Offer* next() const { return next_ ? &*next_ : nullptr; }
    const Shift& shift() const { return shift_; }
    const Receipt& receipt() const { return receipt_; }
    bool orderReady() const { return ready_; }
    // The driver may have the bag: it is ready, and the staff know who it is for.
    bool isHandedOut() const { return ready_ && (asked_ || !offer_.askStaff); }
    bool usesDriveThrough(const World& world) const { return world.inCar && offer_.shop().hasWindow(); }
    // Who drives through asks at the speaker, even for an order that waits on the counter.
    bool mustAsk(const World& world) const { return stage_ == Page::AtStore && !asked_ && (offer_.askStaff || usesDriveThrough(world)); }
    bool isBroughtToWindow(const World& world) const { return stage_ == Page::AtStore && ready_ && asked_ && usesDriveThrough(world); }
    bool photoTaken() const { return photo_; }
    Placement placement(const World& world) const {
        return isHandedOver() || world.bag != Bag::AtDoor ? Placement::Good : placementOf(world.bagAt, offer_.doorway, offer_.facing);
    }
    // The app tells a new driver that the bag stands badly. Later they hear it from the customer.
    Placement hinted(const World& world) const { return record.lifetime < kHintedDeliveries ? placement(world) : Placement::Good; }
    // To the customer's hands, unless they never came for it.
    bool isHandedOver() const { return offer_.note().inPerson && !meeting_.isOver(); }
    // Nobody came to the corner, where food can't be left: support pays, and the driver keeps it.
    bool isKept() const { return offer_.onCorner() && meeting_.isOver(); }
    bool isCustomerHere() const { return isHandedOver() && meeting_.isHere(); }
    const Meeting& meeting() const { return meeting_; }
    const Chat& chat() const { return chat_; }
    // What a customer wrote after the delivery, with their name.
    const std::string& thanks() const { return thanks_.words; }
    bool pausesAfter() const { return pausesAfter_; }
    bool isRuined() const { return hasFood() && condition_ < kRuined; }
    double condition() const { return condition_; }
    int64_t deposited() const { return deposited_; }
    const LateTip& lastTip() const { return lastTip_; }
    // The next refusal would be one too many for Earn by Time.
    bool isLastRefusal(const World& world) const {
        return mode_ == Mode::ByTime && declinedAt_ && world.seconds - *declinedAt_ < kPaidHour;
    }

    double offerSecondsLeft(const World& world) const { return std::max(0.0, offerEnds_ - world.seconds); }
    double secondsUntilLate(const World& world) const { return dueAt_ - world.seconds; }
    double dueAt() const { return dueAt_; }

    // Where the map should lead: the store, then the customer.
    bool target(Point& out) const {
        if (stage_ == Page::ToStore || stage_ == Page::AtStore) out = offer_.store;
        else if (hasFood()) out = offer_.door;
        else return false;
        return true;
    }

    // The place in the game where the store's door or the customer really is, once the world has been looked at.
    void placeTarget(Point at) { (hasFood() ? offer_.door : offer_.store) = at; }

    // An offer nobody has seen yet. Whoever knows the roads may measure its way first.
    const Offer* coming() const { return coming_ ? &coming_->offer : nullptr; }
    // Where the way of an offer begins: where the driver was as it came, or the last customer of the order at hand.
    Point askedFrom() const { return askedFrom_; }
    void measured(float miles) {
        if (coming_) setMiles(coming_->offer, miles), coming_->showBy = 0;
    }

    // A crash or a fall: 1 is a wrecked meal.
    void shake(double harm) {
        if (hasFood()) condition_ = std::max(0.0, condition_ - harm);
    }

    void tick(const World& world) {
        record.startOfDay(world.day, world.weekday);
        addLateTips(world);
        lookOutForRush(world);
        sendThanks(world);
        if (hasOrder() && chat_.step(world.seconds)) tell(Event::CustomerWrote);
        if (coming_) {
            if (world.seconds >= coming_->showBy) show(world);
        } else if (stage_ == Page::Looking) {
            hurryAtHotspot(world);
            if (world.seconds >= nextOfferAt_) receiveOffer(world);
        } else if (stage_ == Page::ToCustomer) {
            lookOutForAddOn(world);
            followTheDriver(world);
        }
        if (extra_ && world.seconds >= offerEnds_) skipAddOn();
        if (stage_ == Page::Offer && world.seconds >= offerEnds_) refuse(world, Event::OfferExpired);
        else if (stage_ == Page::AtStore && !ready_ && world.seconds >= readyAt_) finishCooking();
        else if (stage_ == Page::AtStore && ready_ && world.bag == Bag::InHand) pickUp(world);
        else if (stage_ == Page::ToStore && flatDistance(world.player, offer_.store) < kMarkerReach) arriveAtStore(world);
        else if (stage_ == Page::ToCustomer && flatDistance(world.player, offer_.door) < kMarkerReach) arriveAtDoor(world);
        else if (stage_ == Page::AtCustomer) meet(world);
    }

    void press(Action action, const World& world) {
        const bool isIdle = stage_ == Page::Home || stage_ == Page::Looking || stage_ == Page::Paused;
        switch (action) {
            case Action::GoOnline:
                if (stage_ == Page::Home) stage_ = Page::ChooseMode;
                break;
            case Action::ByOffer: start(Mode::ByOffer, world); break;
            case Action::ByTime: start(Mode::ByTime, world); break;
            case Action::OpenEarnings: overlay(Page::Earnings, isIdle); break;
            case Action::OpenRatings: overlay(Page::Ratings, isIdle); break;
            case Action::OpenHistory: overlay(Page::History, page() == Page::Earnings); break;
            case Action::RemindOfRush: record.remindOfRush = !record.remindOfRush; break;
            case Action::Accept: accept(world); break;
            case Action::Decline: overlay(Page::ConfirmDecline, stage_ == Page::Offer); break;
            case Action::ReallyDecline:
                if (stage_ == Page::Offer) refuse(world, Event::OfferDeclined);
                break;
            case Action::AddToRoute: addToRoute(); break;
            case Action::SkipAddOn: skipAddOn(); break;
            case Action::DropNext: dropNext(); break;
            case Action::Unassign: overlay(Page::ConfirmUnassign, hasOrder()); break;
            case Action::ReallyUnassign: unassign(world); break;
            case Action::KeepOffer:
            case Action::KeepOrder:
            case Action::Back: back(); break;
            case Action::ArrivedAtStore: arriveAtStore(world); break;
            case Action::AskStaff: askStaff(world); break;
            case Action::ConfirmPickup: pickUp(world); break;
            case Action::ArrivedAtCustomer: arriveAtDoor(world); break;
            case Action::TakePhoto:
                if (mayPhotograph(world)) photo_ = true, tell(Event::PhotoTaken);
                break;
            case Action::CompleteDelivery: deliver(world); break;
            case Action::OpenHelp: overlay(Page::HelpPage, hasOrder()); break;
            case Action::OpenMessages: overlay(Page::Messages, hasOrder()); break;
            case Action::SayOnMyWay: write(Topic::OnMyWay, world); break;
            case Action::SayWaiting: write(Topic::StillWaiting, world); break;
            case Action::SayHere: write(Topic::Here, world); break;
            case Action::AskWhichDoor: write(Topic::WhichDoor, world); break;
            case Action::CallCustomer: write(Topic::Call, world); break;
            case Action::PauseAfter:
                if (online()) pausesAfter_ = !pausesAfter_;
                break;
            case Action::KeepDriving:
                if (stage_ == Page::Paid) moveOn(world);
                break;
            case Action::Pause:
                if (stage_ == Page::Looking) stage_ = Page::Paused;
                break;
            case Action::Resume:
                if (stage_ == Page::Paused) look(world);
                break;
            case Action::GoOffline: end(world); break;
            case Action::FastPay: fastPay(world); break;
            case Action::CloseSummary:
                if (stage_ == Page::Ended) stage_ = Page::Home;
                break;
            case Action::ToHotspot:
            case Action::Directions: break;  // the map's work
        }
    }

    // Says what is wrong when it is FALSE.
    bool mayPhotograph(const World& world) {
        if (stage_ != Page::AtCustomer || isHandedOver() || isKept() || photo_) return false;
        if (flatDistance(world.player, offer_.door) > kDoorReach) return tell(Event::TooFar), false;
        if (!world.onFoot) return tell(Event::NotOnFoot), false;
        if (world.bag != Bag::Unknown && world.bag != Bag::AtDoor) return tell(Event::PutBagDownFirst), false;
        return true;
    }

    // Whether Back stays in the app. FALSE: it leaves it, and a shift goes on in the background.
    bool backStaysInApp() const { return !overlays_.empty() || stage_ == Page::ChooseMode || stage_ == Page::Ended; }

    std::vector<Event> takeEvents() {
        std::vector<Event> events;
        events.swap(events_);
        return events;
    }

private:
    struct Thanks {
        std::string words;
        double at = 0;  // when it comes, 0 once it has
    };
    struct Coming {
        Offer offer;
        Point from;
        double showBy = 0;
        bool isAddOn = false;
    };

    void tell(Event event) { events_.push_back(event); }
    void overlay(Page page, bool allowed) {
        if (allowed && this->page() != page) overlays_.push_back(page);
    }
    void close(Page page) { std::erase(overlays_, page); }
    void back() {
        if (page() == Page::AddOn) skipAddOn();
        else if (!overlays_.empty()) overlays_.pop_back();
        else if (stage_ == Page::ChooseMode || stage_ == Page::Ended) stage_ = Page::Home;
    }

    void start(Mode mode, const World& world) {
        if (stage_ != Page::ChooseMode) return;
        mode_ = mode;
        shift_ = {};
        shift_.startedAt = world.seconds;
        declinedAt_.reset();
        warnedNoStores_ = pausesAfter_ = false;
        tell(Event::WentOnline);
        look(world);
    }

    void look(const World& world) {
        stage_ = Page::Looking;
        hurried_ = false;
        nextOfferAt_ = world.seconds + averageWaitSeconds(demandAt(world.hour)) * waitFactor * random_.between(0.4, 1.6);
    }

    void hurryAtHotspot(const World& world) {
        if (hurried_ || !isAtHotspot(world.player, world.hour)) return;
        hurried_ = true;
        nextOfferAt_ = world.seconds + (nextOfferAt_ - world.seconds) / 2;
    }

    void receiveOffer(const World& world) {
        Coming coming{{}, world.player, world.seconds + kMeasureSeconds, false};
        if (!makeBestOffer(random_, {world.player, world.hour, mode_, record.tier(), chances}, coming.offer)) {
            if (!warnedNoStores_) tell(Event::NoStoresNear);
            warnedNoStores_ = true;
            look(world);
            return;
        }
        warnedNoStores_ = false;
        await(coming);
    }

    void await(const Coming& coming) { coming_ = coming, askedFrom_ = coming.from; }

    void show(const World& world) {
        const Coming shown = *coming_;
        coming_.reset();
        if (stage_ != (shown.isAddOn ? Page::ToCustomer : Page::Looking)) return;
        offerEnds_ = world.seconds + kOfferSeconds;
        shift_.offers++;
        if (shown.isAddOn) {
            extra_ = shown.offer;
            overlay(Page::AddOn, true);
            tell(Event::AddOnArrived);
            return;
        }
        offer_ = shown.offer;
        dueAt_ = offerEnds_ + offer_.secondsAllowed;
        overlays_.clear();
        stage_ = Page::Offer;
        tell(Event::OfferArrived);
    }

    void accept(const World& world) {
        if (stage_ != Page::Offer) return;
        record.accepted.add(1);
        shift_.accepted++;
        begin(offer_, dueAt_, world);
        tell(Event::OfferAccepted);
    }

    void begin(const Offer& order, double dueAt, const World& world) {
        offer_ = order;
        acceptedAt_ = world.seconds;
        dueAt_ = dueAt;
        overlays_.clear();
        stage_ = Page::ToStore;
        ready_ = asked_ = wasPatient_ = false;
        condition_ = 1;
        receipt_ = {};
        addOnAt_.reset();
        beginDrop(world);
        if (random_.chance(chances.firstText)) chat_.hear(Cue::FirstText, offer_, random_, world.seconds + random_.between(5.0, 12.0));
    }

    void beginDrop(const World& world) {
        photo_ = false;
        meeting_.begin(offer_, world.hasPeople);
        chat_.begin();
        nearest_.reset();
        sawDetour_ = isImpatient_ = false;
    }

    // The customer sees on their map how the driver gets on.
    void followTheDriver(const World& world) {
        if (world.roadLeft > 0) nearest_ = std::min(nearest_.value_or(world.roadLeft), world.roadLeft);
        if (nearest_ && world.roadLeft > *nearest_ + kDetour && !std::exchange(sawDetour_, true)) {
            chat_.hear(Cue::WrongTurnText, offer_, random_, world.seconds + random_.between(2.0, 4.0));
        } else if (secondsUntilLate(world) < kImpatientFrom && !std::exchange(isImpatient_, true)) {
            chat_.hear(Cue::ImpatientText, offer_, random_, world.seconds + random_.between(1.0, 5.0));
        }
    }

    std::string writes(Cue cue) { return offer_.who().name + (": " + lineOf(offer_.who().voice, cue, random_)); }
    Cue cueForThanks(bool isOnTime) const { return isRuined() ? Cue::ThanksRuined : isOnTime ? Cue::ThanksGood : Cue::ThanksLate; }
    static Cue cueFor(Placement place) { return place == Placement::InTheWay ? Cue::BagInTheWay : Cue::BagTooFar; }
    void sendThanks(const World& world) {
        if (!thanks_.at || world.seconds < thanks_.at) return;
        thanks_.at = 0;
        tell(Event::CustomerThanks);
    }

    void refuse(const World& world, Event how) {
        overlays_.clear();
        record.accepted.add(0);
        tell(how);
        countDecline(world);
        moveOn(world);
    }

    // Earn by Time allows one refusal an hour. After the second one the shift goes on by offer.
    void countDecline(const World& world) {
        if (isLastRefusal(world)) mode_ = Mode::ByOffer, tell(Event::RemovedFromByTime);
        declinedAt_ = world.seconds;
    }

    // What comes after an order: the next one that was taken on the way, the break that was asked for, or new offers.
    void moveOn(const World& world) {
        overlays_.clear();
        if (next_) {
            const Offer order = *next_;
            next_.reset();
            begin(order, world.seconds + order.secondsAllowed, world);
            tell(Event::NextOrderBegan);
        } else if (pausesAfter_) {
            pausesAfter_ = false;
            stage_ = Page::Paused;
        } else {
            look(world);
        }
    }

    // Another order for a driver on the way to a customer: its restaurant is near that customer.
    void lookOutForAddOn(const World& world) {
        if (!addOnAt_ || world.seconds < *addOnAt_) return;
        addOnAt_.reset();
        if (pausesAfter_) return;
        Coming coming{{}, offer_.later.empty() ? offer_.door : offer_.later.back().door, world.seconds + kMeasureSeconds, true};
        if (makeBestOffer(random_, {coming.from, world.hour, mode_, record.tier(), chances}, coming.offer)) await(coming);
    }

    void addToRoute() {
        if (!extra_) return;
        next_ = std::exchange(extra_, std::nullopt);
        record.accepted.add(1);
        shift_.accepted++;
        close(Page::AddOn);
        tell(Event::OfferAccepted);
    }

    // It is a favour, so saying no costs nothing.
    void skipAddOn() {
        if (!extra_) return;
        extra_.reset();
        shift_.offers--;
        close(Page::AddOn);
        tell(Event::AddOnGone);
    }

    void dropNext() {
        if (!next_ || stage_ != Page::Paid) return;
        next_.reset();
        record.completed.add(0);
        tell(Event::Unassigned);
    }

    void arriveAtStore(const World& world) {
        if (stage_ != Page::ToStore) return;
        if (flatDistance(world.player, offer_.store) > kStoreReach) return tell(Event::TooFar);
        stage_ = Page::AtStore;
        const bool waiting = random_.chance(demandAt(world.hour) == Demand::VeryBusy ? 0.7 : 0.4);
        readyAt_ = world.seconds + (waiting ? random_.between(6.0, 24.0) : 1.5);
    }

    void finishCooking() {
        ready_ = true;
        tell(Event::OrderReady);
        if (asked_) tell(Event::StaffBringIt);
    }

    void askStaff(const World& world) {
        if (!mustAsk(world)) return;
        asked_ = true;
        tell(ready_ ? Event::StaffBringIt : Event::StaffTookName);
    }

    void pickUp(const World& world) {
        if (stage_ != Page::AtStore) return;
        if (!ready_) return tell(Event::StillCooking);
        if (world.bag == Bag::Waiting) return tell(mustAsk(world) ? Event::AskStaffFirst : Event::TakeBagFirst);
        if (!world.onFoot && world.bag != Bag::InHand) return tell(Event::NotOnFoot);  // at a drive-through window it is in their hand
        stage_ = Page::ToCustomer;
        if (random_.chance(chances.addOn)) addOnAt_ = world.seconds + random_.between(8.0, 25.0);
        tell(Event::PickedUp);
    }

    void arriveAtDoor(const World& world) {
        if (stage_ != Page::ToCustomer) return;
        if (flatDistance(world.player, offer_.door) > kDoorReach) return tell(Event::TooFar);
        stage_ = Page::AtCustomer;
        tell(Event::ReachedDoor);
    }

    void write(Topic topic, const World& world) {
        if (!hasOrder()) return;
        chat_.write(topic, offer_, random_, world.seconds);
        if (topic == Topic::StillWaiting && stage_ == Page::AtStore && !ready_ && !std::exchange(wasPatient_, true)) dueAt_ += kPatience;
        if (stage_ == Page::AtCustomer && (topic == Topic::Here || topic == Topic::Call)) meeting_.announce(world.seconds);
    }

    void meet(const World& world) {
        if (meeting_.runsOut(world.seconds)) tell(Event::CustomerNeverCame);
    }

    void deliver(const World& world) {
        if (stage_ != Page::AtCustomer) return;
        if (!isKept()) {
            if (flatDistance(world.player, offer_.door) > kDoorReach) return tell(Event::TooFar);
            if (!world.onFoot) return tell(Event::NotOnFoot);
            if (!isHandedOver() && !photo_) return tell(Event::PhotoFirst);
            if (isHandedOver() && !meeting_.isHere()) return tell(Event::CustomerNotOut);
            if (isHandedOver() && world.bag != Bag::Unknown && world.bag != Bag::Given) return tell(Event::HandBagFirst);
        }
        finishDrop(world);
        overlays_.clear();
        if (offer_.nextDrop()) {
            stage_ = Page::ToCustomer;
            beginDrop(world);
            tell(Event::StopDone);
            return;
        }
        finishOrder(world);
    }

    void finishDrop(const World& world) {
        const bool isOnTime = world.seconds <= dueAt_;
        const bool isLeftForThem = !isHandedOver() && offer_.presence != Presence::Away;
        const Placement place = placement(world);
        const bool complains = isLeftForThem && place != Placement::Good && random_.chance(chances.complaint);
        if (complains || (isLeftForThem && random_.chance(chances.thanks))) thanks_ = Thanks{writes(complains && !isRuined() ? cueFor(place) : cueForThanks(isOnTime)), world.seconds + random_.between(4.0, 9.0)};
        receipt_.tip += offer_.tip;
        receipt_.drops++;
        receipt_.onTime = receipt_.onTime && isOnTime;
        record.completed.add(1);
        record.onTime.add(isOnTime);
        record.lifetime++;
        record.today().deliveries++;
        shift_.delivered++;
        if (isKept()) {
            receipt_.review = "Nobody came. Support paid you, and the food is yours.";
            return;
        }
        const int stars = std::max(1, starsFor(world.seconds - dueAt_) - complains);
        receipt_.stars = std::min(receipt_.stars, stars);
        receipt_.review = std::string("\"") + (complains && !isDamaged() ? reviewOf(place) : reviewFor(stars, !isOnTime)) + "\"";
        record.ratings.add(stars);
        if (random_.chance(chances.lateTip)) lateTips_.push_back({offer_.who().name, random_.between(4, 24) * 25, world.seconds + random_.between(60.0, 200.0)});
    }

    void finishOrder(const World& world) {
        receipt_.basePay = offer_.basePay, receipt_.peakPay = offer_.peakPay;
        if (offer_.hourly) payForTime(world);
        shift_.activeSeconds += world.seconds - acceptedAt_;
        earn(receipt_.total());
        stage_ = Page::Paid;
        tell(Event::Delivered);
    }

    void earn(int cents) {
        record.earn(cents);
        if (online()) shift_.earned += cents;
    }

    // From accepting to handing over, and at most twice the estimate: a nap on the way is not work.
    void payForTime(const World& world) {
        const int minutes = static_cast<int>(std::lround((world.seconds - acceptedAt_) * 60 / kPaidHour));
        receipt_.minutes = std::clamp(minutes, 1, offer_.minutes * 2);
        receipt_.basePay = timePay(offer_.hourly, receipt_.minutes), receipt_.peakPay = timePay(offer_.hourlyPeak, receipt_.minutes);
    }

    int starsFor(double secondsLate) {
        int stars = 5;
        if (secondsLate > 0) stars--;
        if (secondsLate > 60) stars--;
        if (secondsLate > 180) stars--;
        if (isDamaged()) stars--;
        if (condition_ < kRuined) stars -= 2;
        if (stars == 5 && random_.chance(0.08)) stars--;  // some people never give five
        return std::clamp(stars, 1, 5);
    }

    bool isDamaged() const { return condition_ < 0.8; }

    const char* reviewOf(Placement place) {
        const auto& reviews = place == Placement::InTheWay ? kBlockedReviews : kFarReviews;
        return reviews[random_.below(static_cast<int>(std::size(reviews)))];
    }
    const char* reviewFor(int stars, bool isLate) {
        std::vector<const char*> fitting;
        for (const Review& review : kReviews)
            if (review.suits(stars, isLate, isDamaged())) fitting.push_back(review.words);
        return fitting.empty() ? "Thanks." : fitting[static_cast<size_t>(random_.below(static_cast<int>(fitting.size())))];
    }

    // Food that is ruined is nobody's order any more: support cancels it, pays the way and leaves the rate alone.
    void unassign(const World& world) {
        if (!hasOrder()) return;
        shift_.activeSeconds += world.seconds - acceptedAt_;
        if (extra_) skipAddOn();
        if (isRuined() || receipt_.drops) earn(offer_.basePay + receipt_.tip);
        if (isRuined()) {
            tell(Event::SupportCancelled);
        } else {
            for (int left = offer_.drops(); left > 0; left--) record.completed.add(0);
            tell(Event::Unassigned);
            countDecline(world);
        }
        moveOn(world);
    }

    void addLateTips(const World& world) {
        if (lateTips_.empty() || world.seconds < lateTips_.front().at) return;
        lastTip_ = lateTips_.front();
        lateTips_.erase(lateTips_.begin());
        earn(lastTip_.cents);
        tell(Event::TipAdded);
    }

    // The reminder is for who isn't at work as the busy hours begin.
    void lookOutForRush(const World& world) {
        const bool isRush = demandAt(world.hour) == Demand::VeryBusy, isIdle = !online() || stage_ == Page::Paused;
        if (record.remindOfRush && isIdle && isRush && !wasRush_) tell(Event::RushBegan);
        wasRush_ = isRush;
    }

    void end(const World& world) {
        if (stage_ == Page::Looking || stage_ == Page::Paused || (stage_ == Page::Paid && !next_)) finish(world);
    }

    // Everything earned goes to the wallet when the driver goes offline, free of charge.
    void finish(const World& world) {
        overlays_.clear();
        coming_.reset();
        if (shift_.accepted) record.today().onlineSeconds += static_cast<int>(world.seconds - shift_.startedAt), record.today().activeSeconds += static_cast<int>(shift_.activeSeconds);
        stage_ = Page::Ended;
        payOut(0);
        tell(Event::WentOffline);
    }

    void fastPay(const World& world) {
        if (page() != Page::Earnings) return;
        if (record.lastFastPayDay == world.day) return tell(Event::PaidOutToday);
        if (payOut(kFastPayFee)) record.lastFastPayDay = world.day;
        else tell(Event::NothingToPayOut);
    }

    bool payOut(int64_t fee) {
        deposited_ = record.payOutDollars(fee);
        if (deposited_ > 0) tell(Event::Deposited);
        return deposited_ > 0;
    }

    Random random_;
    Page stage_ = Page::Home;
    std::vector<Page> overlays_;
    Mode mode_ = Mode::ByOffer;
    Offer offer_;
    std::optional<Offer> extra_, next_;
    std::optional<Coming> coming_;
    Point askedFrom_;
    Shift shift_;
    Receipt receipt_;
    Meeting meeting_;
    Chat chat_;
    std::vector<Event> events_;
    double nextOfferAt_ = 0, offerEnds_ = 0, readyAt_ = 0, dueAt_ = 0, acceptedAt_ = 0, condition_ = 1;
    int64_t deposited_ = 0;
    std::optional<double> declinedAt_, addOnAt_;
    std::vector<LateTip> lateTips_;
    LateTip lastTip_;
    bool ready_ = false, asked_ = false, photo_ = false, warnedNoStores_ = false, wasRush_ = true;
    bool wasPatient_ = false, pausesAfter_ = false, hurried_ = false, isImpatient_ = false, sawDetour_ = false;
    std::optional<float> nearest_;  // that the driver has been to the customer, along the road
    Thanks thanks_;
};

}  // namespace hotbox
