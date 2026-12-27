#pragma once
#include <algorithm>
#include <string>
#include <vector>

#include "offer.h"
#include "record.h"

namespace hotbox {

enum class Page {
    Home, ChooseMode, Looking, Paused, Offer, ConfirmDecline, ToStore, AtStore, ToCustomer, AtCustomer, ConfirmUnassign,
    Paid, Ended, Earnings, Ratings,
};

enum class Action {
    GoOnline, ByOffer, ByTime, OpenEarnings, OpenRatings, Accept, Decline, KeepOffer, ReallyDecline, Directions, ArrivedAtStore,
    ConfirmPickup, ArrivedAtCustomer, TakePhoto, CompleteDelivery, Unassign, KeepOrder, ReallyUnassign, KeepDriving, Pause,
    Resume, GoOffline, FastPay, CloseSummary, Back,
};

enum class Event {
    WentOnline, OfferArrived, OfferExpired, OfferDeclined, OfferAccepted, OrderReady, PickedUp, ReachedDoor, PhotoTaken,
    Delivered, Unassigned, Deposited, TooFar, NotOnFoot, StillCooking, PhotoFirst, TakeBagFirst, PutBagDownFirst, HandBagFirst,
    NothingToPayOut, PaidOutToday, RemovedFromByTime,
    WentOffline, NoStoresNear,
};

// Where the bag of the order is. Unknown: there is no bag in the world, and the app takes the driver's word for it.
enum class Bag { Unknown, Waiting, InHand, InTrunk, OnGround, AtDoor, Given };

struct World {
    double seconds = 0;  // of play, not of the game's clock
    int hour = 12;
    int day = 0;
    Point player;
    bool onFoot = true;
    Bag bag = Bag::Unknown;
};

struct Shift {
    int offers = 0, accepted = 0, delivered = 0;
    int64_t earned = 0;
    double startedAt = 0;
};

struct Receipt {
    int basePay = 0, peakPay = 0, tip = 0;
    int stars = 5;
    bool onTime = true;
    std::string review;
    int total() const { return basePay + peakPay + tip; }
};

class Driver {
public:
    static constexpr double kOfferSeconds = 45;
    static constexpr float kStoreReach = 45, kDoorReach = 30;
    static constexpr float kMarkerReach = 9;  // who stands on the marker has arrived
    static constexpr int kFastPayFee = 199;

    explicit Driver(uint64_t seed) : random_(seed) {}

    Record record;
    double waitFactor = 1;  // of the time between offers

    Page page() const { return overlay_ != kNoOverlay ? static_cast<Page>(overlay_) : stage_; }
    // Where the order is, whatever question a page asks on top of it.
    Page stage() const { return stage_; }
    bool online() const { return stage_ != Page::Home && stage_ != Page::ChooseMode && stage_ != Page::Ended; }
    bool hasOrder() const {
        return stage_ == Page::ToStore || stage_ == Page::AtStore || stage_ == Page::ToCustomer || stage_ == Page::AtCustomer;
    }
    bool hasFood() const { return stage_ == Page::ToCustomer || stage_ == Page::AtCustomer; }
    Mode mode() const { return mode_; }
    const Offer& offer() const { return offer_; }
    const Shift& shift() const { return shift_; }
    const Receipt& receipt() const { return receipt_; }
    bool orderReady() const { return ready_; }
    bool photoTaken() const { return photo_; }
    double condition() const { return condition_; }
    int64_t deposited() const { return deposited_; }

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

    // A crash or a fall: 1 is a wrecked meal.
    void shake(double harm) {
        if (hasFood()) condition_ = std::max(0.0, condition_ - harm);
    }

    void tick(const World& world) {
        record.startOfDay(world.day);
        if (stage_ == Page::Looking && world.seconds >= nextOfferAt_) receiveOffer(world);
        else if (stage_ == Page::Offer && world.seconds >= offerEnds_) refuse(world, Event::OfferExpired);
        else if (stage_ == Page::AtStore && !ready_ && world.seconds >= readyAt_) ready_ = true, tell(Event::OrderReady);
        else if (stage_ == Page::AtStore && ready_ && world.bag == Bag::InHand) pickUp(world);
        else if (stage_ == Page::ToStore && flatDistance(world.player, offer_.store) < kMarkerReach) arriveAtStore(world);
        else if (stage_ == Page::ToCustomer && flatDistance(world.player, offer_.door) < kMarkerReach) arriveAtDoor(world);
    }

    void press(Action action, const World& world) {
        switch (action) {
            case Action::GoOnline:
                if (stage_ == Page::Home) stage_ = Page::ChooseMode;
                break;
            case Action::ByOffer: start(Mode::ByOffer, world); break;
            case Action::ByTime: start(Mode::ByTime, world); break;
            case Action::OpenEarnings: overlay(Page::Earnings, stage_ == Page::Home || stage_ == Page::Looking || stage_ == Page::Paused); break;
            case Action::OpenRatings: overlay(Page::Ratings, stage_ == Page::Home || stage_ == Page::Looking || stage_ == Page::Paused); break;
            case Action::Accept: accept(); break;
            case Action::Decline: overlay(Page::ConfirmDecline, stage_ == Page::Offer); break;
            case Action::ReallyDecline:
                if (stage_ == Page::Offer) refuse(world, Event::OfferDeclined);
                break;
            case Action::Unassign: overlay(Page::ConfirmUnassign, hasOrder()); break;
            case Action::ReallyUnassign: unassign(world); break;
            case Action::KeepOffer:
            case Action::KeepOrder:
            case Action::Back: back(); break;
            case Action::ArrivedAtStore: arriveAtStore(world); break;
            case Action::ConfirmPickup: pickUp(world); break;
            case Action::ArrivedAtCustomer: arriveAtDoor(world); break;
            case Action::TakePhoto: takePhoto(world); break;
            case Action::CompleteDelivery: deliver(world); break;
            case Action::KeepDriving:
                if (stage_ == Page::Paid) look(world);
                break;
            case Action::Pause:
                if (stage_ == Page::Looking) stage_ = Page::Paused;
                break;
            case Action::Resume:
                if (stage_ == Page::Paused) look(world);
                break;
            case Action::GoOffline: end(); break;
            case Action::FastPay: fastPay(world); break;
            case Action::CloseSummary:
                if (stage_ == Page::Ended) stage_ = Page::Home;
                break;
            case Action::Directions: break;  // the map's work
        }
    }

    // Whether Back stays in the app. FALSE: it leaves it, and a shift goes on in the background.
    bool backStaysInApp() const { return overlay_ != kNoOverlay || stage_ == Page::ChooseMode || stage_ == Page::Ended; }

    std::vector<Event> takeEvents() {
        std::vector<Event> events;
        events.swap(events_);
        return events;
    }

private:
    static constexpr int kNoOverlay = -1;

    void tell(Event event) { events_.push_back(event); }
    void overlay(Page page, bool allowed) {
        if (allowed) overlay_ = static_cast<int>(page);
    }
    void back() {
        if (overlay_ != kNoOverlay) overlay_ = kNoOverlay;
        else if (stage_ == Page::ChooseMode || stage_ == Page::Ended) stage_ = Page::Home;
    }

    void start(Mode mode, const World& world) {
        if (stage_ != Page::ChooseMode) return;
        mode_ = mode;
        shift_ = {};
        shift_.startedAt = world.seconds;
        declines_ = 0;
        warnedNoStores_ = false;
        tell(Event::WentOnline);
        look(world);
    }

    void look(const World& world) {
        stage_ = Page::Looking;
        nextOfferAt_ = world.seconds + averageWaitSeconds(demandAt(world.hour)) * waitFactor * random_.between(0.4, 1.6);
    }

    void receiveOffer(const World& world) {
        if (!makeOffer(random_, world.player, world.hour, mode_, offer_)) {
            if (!warnedNoStores_) tell(Event::NoStoresNear);
            warnedNoStores_ = true;
            look(world);
            return;
        }
        warnedNoStores_ = false;
        overlay_ = kNoOverlay;
        stage_ = Page::Offer;
        offerEnds_ = world.seconds + kOfferSeconds;
        dueAt_ = offerEnds_ + offer_.secondsAllowed;
        shift_.offers++;
        tell(Event::OfferArrived);
    }

    void accept() {
        if (stage_ != Page::Offer) return;
        overlay_ = kNoOverlay;
        record.accepted.add(1);
        shift_.accepted++;
        stage_ = Page::ToStore;
        ready_ = photo_ = false;
        condition_ = 1;
        tell(Event::OfferAccepted);
    }

    void refuse(const World& world, Event how) {
        overlay_ = kNoOverlay;
        record.accepted.add(0);
        tell(how);
        countDecline(world);
    }

    // Earn by Time allows one refusal; the second one ends the mode, and with it the shift.
    void countDecline(const World& world) {
        if (mode_ == Mode::ByTime && ++declines_ >= 2) {
            tell(Event::RemovedFromByTime);
            finish();
        } else {
            look(world);
        }
    }

    void arriveAtStore(const World& world) {
        if (stage_ != Page::ToStore) return;
        if (flatDistance(world.player, offer_.store) > kStoreReach) return tell(Event::TooFar);
        stage_ = Page::AtStore;
        const bool waiting = random_.chance(demandAt(world.hour) == Demand::VeryBusy ? 0.7 : 0.4);
        readyAt_ = world.seconds + (waiting ? random_.between(6.0, 24.0) : 1.5);
    }

    void pickUp(const World& world) {
        if (stage_ != Page::AtStore) return;
        if (!world.onFoot) return tell(Event::NotOnFoot);
        if (!ready_) return tell(Event::StillCooking);
        if (world.bag == Bag::Waiting) return tell(Event::TakeBagFirst);
        stage_ = Page::ToCustomer;
        tell(Event::PickedUp);
    }

    void arriveAtDoor(const World& world) {
        if (stage_ != Page::ToCustomer) return;
        if (flatDistance(world.player, offer_.door) > kDoorReach) return tell(Event::TooFar);
        stage_ = Page::AtCustomer;
        tell(Event::ReachedDoor);
    }

    void takePhoto(const World& world) {
        if (stage_ != Page::AtCustomer || inPerson(offer_.note().handoff) || photo_) return;
        if (flatDistance(world.player, offer_.door) > kDoorReach) return tell(Event::TooFar);
        if (!world.onFoot) return tell(Event::NotOnFoot);
        if (world.bag != Bag::Unknown && world.bag != Bag::AtDoor) return tell(Event::PutBagDownFirst);
        photo_ = true;
        tell(Event::PhotoTaken);
    }

    void deliver(const World& world) {
        if (stage_ != Page::AtCustomer) return;
        if (flatDistance(world.player, offer_.door) > kDoorReach) return tell(Event::TooFar);
        if (!world.onFoot) return tell(Event::NotOnFoot);
        if (!inPerson(offer_.note().handoff) && !photo_) return tell(Event::PhotoFirst);
        if (inPerson(offer_.note().handoff) && world.bag != Bag::Unknown && world.bag != Bag::Given) return tell(Event::HandBagFirst);
        receipt_ = {offer_.basePay, offer_.peakPay, offer_.tip, 5, world.seconds <= dueAt_, {}};
        receipt_.stars = starsFor(world.seconds - dueAt_);
        receipt_.review = kReviews[receipt_.stars - 1][random_.below(3)];
        record.completed.add(1);
        record.onTime.add(receipt_.onTime);
        record.ratings.add(receipt_.stars);
        record.lifetime++;
        record.earn(receipt_.total());
        shift_.delivered++;
        shift_.earned += receipt_.total();
        stage_ = Page::Paid;
        overlay_ = kNoOverlay;
        tell(Event::Delivered);
    }

    int starsFor(double secondsLate) {
        int stars = 5;
        if (secondsLate > 0) stars--;
        if (secondsLate > 60) stars--;
        if (secondsLate > 180) stars--;
        if (condition_ < 0.8) stars--;
        if (condition_ < 0.4) stars -= 2;
        if (stars == 5 && random_.chance(0.08)) stars--;  // some people never give five
        return std::clamp(stars, 1, 5);
    }

    void unassign(const World& world) {
        if (!hasOrder()) return;
        overlay_ = kNoOverlay;
        record.completed.add(0);
        tell(Event::Unassigned);
        countDecline(world);
    }

    void end() {
        if (stage_ == Page::Looking || stage_ == Page::Paused || stage_ == Page::Paid) finish();
    }

    // Everything earned goes to the wallet when the driver goes offline, free of charge.
    void finish() {
        overlay_ = kNoOverlay;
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
    int overlay_ = kNoOverlay;
    Mode mode_ = Mode::ByOffer;
    Offer offer_;
    Shift shift_;
    Receipt receipt_;
    std::vector<Event> events_;
    double nextOfferAt_ = 0, offerEnds_ = 0, readyAt_ = 0, dueAt_ = 0, condition_ = 1;
    int64_t deposited_ = 0;
    int declines_ = 0;
    bool ready_ = false, photo_ = false, warnedNoStores_ = false;
};

}  // namespace hotbox
