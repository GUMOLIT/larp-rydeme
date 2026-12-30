// The job: from going online to being paid. Knows nothing of the game; World tells it what is going on.
#pragma once
#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "chat.h"
#include "record.h"
#include "ride.h"
#include "steps.h"

namespace rydeme {

class Driver {
public:
    static constexpr double kRequestSeconds = 40;
    static constexpr double kNoShowSeconds = 35;    // that a driver waits before they may leave with a fee
    static constexpr double kGivesUpAfter = 150;    // seconds late until the passenger takes another ride
    static constexpr double kPaidSeconds = 25;      // the receipt goes by itself after this
    static constexpr double kLeavingSeconds = 14;   // nobody takes longer to get out
    static constexpr double kMeasureSeconds = 2;
    static constexpr int kNoShowFee = 500, kInstantPayFee = 199;
    static constexpr double kFedUp = 0.3;           // a passenger with less comfort than this wants out
    static constexpr double kShaken = 0.8;
    static constexpr float kDetour = 300;           // metres in the wrong direction until a passenger notices
    static constexpr float kTooFast = 47;           // metres a second, 105 mph
    static constexpr float kLeftBehind = 200;       // metres between driver and pickup until they are on the way again

    explicit Driver(uint64_t seed) : random_(seed) {}

    Record record;
    double waitFactor = 1;  // of the time between requests
    Chances chances;

    Page page() const { return overlays_.empty() ? stage_ : overlays_.back(); }
    // Where the ride is, whatever page lies on top of it.
    Page stage() const { return stage_; }
    bool online() const { return stage_ != Page::Home && stage_ != Page::ChooseProduct && stage_ != Page::Ended; }
    bool hasRide() const { return stage_ == Page::ToPickup || stage_ == Page::AtPickup || stage_ == Page::OnTrip; }
    bool onTrip() const { return stage_ == Page::OnTrip; }
    Product product() const { return product_; }
    const Ride& ride() const { return ride_; }
    const Shift& shift() const { return shift_; }
    const Receipt& receipt() const { return receipt_; }
    const Chat& chat() const { return chat_; }
    bool pausesAfter() const { return pausesAfter_; }
    double comfort() const { return comfort_; }
    bool wantsOut() const { return onTrip() && comfort_ < kFedUp; }
    // The car stands where the ride ends, and the passenger is on their way out.
    bool isLettingOut() const { return onTrip() && leavingSince_.has_value(); }
    // Nobody came for so long that the driver may go, and is paid for it.
    bool mayLeaveNoShow(const World& world) const {
        return stage_ == Page::AtPickup && world.seconds - arrivedAt_ >= kNoShowSeconds && (world.passenger == Seat::NotHere || (world.passenger == Seat::Unknown && !ride_.comes));
    }
    double noShowSecondsLeft(const World& world) const { return std::max(0.0, kNoShowSeconds - (world.seconds - arrivedAt_)); }
    int64_t deposited() const { return deposited_; }
    const LateTip& lastTip() const { return lastTip_; }
    // What the passenger said last, for the page and the subtitle.
    const std::string& said() const { return said_; }
    Cue saidCue() const { return saidCue_; }

    double requestSecondsLeft(const World& world) const { return std::max(0.0, requestEnds_ - world.seconds); }
    // When the passenger expects the car, or to be there.
    double dueAt() const { return dueAt_; }
    double secondsUntilLate(const World& world) const { return dueAt_ - world.seconds; }

    // Where the map should lead.
    bool target(Point& out) const {
        if (!hasRide()) return false;
        out = stop().curb;
        return true;
    }
    const Stop& stop() const { return onTrip() ? ride_.dropoff : ride_.pickup; }

    // A request nobody has seen yet. Whoever knows the roads may measure its way first.
    const Ride* coming() const { return coming_ ? &coming_->ride : nullptr; }
    Point askedFrom() const { return askedFrom_; }
    void measured(float away, float trip) {
        if (coming_) setMiles(coming_->ride, away, trip), coming_->showBy = 0;
    }

    // A crash: 1 is as bad as it gets.
    void shake(double harm) {
        if (!onTrip() || harm <= 0) return;
        comfort_ = std::max(0.0, comfort_ - harm), rough_ += harm;
        if (harm > 0.05) say(Cue::Crash);
    }

    void tick(const World& world) {
        record.startOfDay(world.day, world.weekday);
        now_ = world.seconds;
        addLateTips(world);
        lookOutForRush(world);
        if (hasRide() && !onTrip() && chat_.step(world.seconds)) tell(Event::PassengerWrote);
        switch (stage_) {
            case Page::Looking: look(world); break;
            case Page::Request:
                if (world.seconds >= requestEnds_) refuse(world, Event::RequestExpired);
                break;
            case Page::ToPickup: driveToPickup(world); break;
            case Page::AtPickup: waitAtPickup(world); break;
            case Page::OnTrip: travel(world); break;
            case Page::Paid:
                if (page() == Page::Paid && world.seconds - paidAt_ > kPaidSeconds) moveOn(world);
                break;
            default: break;
        }
    }

    void press(Action action, const World& world) {
        const bool isIdle = stage_ == Page::Home || stage_ == Page::Looking || stage_ == Page::Paused;
        now_ = world.seconds;
        switch (action) {
            case Action::GoOnline:
                if (stage_ == Page::Home) stage_ = Page::ChooseProduct;
                break;
            case Action::Standard: start(Product::Standard, world); break;
            case Action::Premium: start(Product::Premium, world); break;
            case Action::OpenEarnings: overlay(Page::Earnings, isIdle); break;
            case Action::OpenRatings: overlay(Page::Ratings, isIdle); break;
            case Action::OpenHistory: overlay(Page::History, page() == Page::Earnings); break;
            case Action::OpenHelp: overlay(Page::HelpPage, hasRide()); break;
            case Action::OpenMessages: overlay(Page::Messages, hasRide() && !onTrip()); break;
            case Action::RemindOfRush: record.remindOfRush = !record.remindOfRush; break;
            case Action::Accept: accept(world); break;
            case Action::Decline: overlay(Page::ConfirmDecline, stage_ == Page::Request); break;
            case Action::ReallyDecline:
                if (stage_ == Page::Request) refuse(world, Event::RequestDeclined);
                break;
            case Action::KeepRequest:
            case Action::KeepRide:
            case Action::Back: back(); break;
            case Action::StartTrip: startByHand(world); break;
            case Action::EndTrip: endByHand(world); break;
            case Action::NoShow: leaveNoShow(world); break;
            case Action::Cancel: overlay(Page::ConfirmCancel, hasRide()); break;
            case Action::ReallyCancel: cancel(world); break;
            case Action::KeepDriving:
                if (stage_ == Page::Paid) moveOn(world);
                break;
            case Action::Pause:
                if (stage_ == Page::Looking) coming_.reset(), stage_ = Page::Paused;
                break;
            case Action::PauseAfter:
                if (online()) pausesAfter_ = !pausesAfter_;
                break;
            case Action::Resume:
                if (stage_ == Page::Paused) beginLooking(world);
                break;
            case Action::GoOffline: end(world); break;
            case Action::InstantPay: instantPay(world); break;
            case Action::CloseSummary:
                if (stage_ == Page::Ended) stage_ = Page::Home;
                break;
            case Action::SayOnMyWay: write(Topic::OnMyWay, world); break;
            case Action::SayHere: write(Topic::Here, world); break;
            case Action::AskWhere: write(Topic::Where, world); break;
            case Action::CallPassenger: write(Topic::Call, world); break;
            case Action::ToBusyArea:
            case Action::Directions: break;  // the map's work
        }
    }

    // Whether Back stays in the app. FALSE: it leaves it, and a shift goes on in the background.
    bool backStaysInApp() const { return !overlays_.empty() || stage_ == Page::ChooseProduct || stage_ == Page::Ended; }

    std::vector<Event> takeEvents() { return std::exchange(events_, {}); }

private:
    struct Coming {
        Ride ride;
        double showBy = 0;
    };

    void tell(Event event) { events_.push_back(event); }
    void overlay(Page page, bool allowed) {
        if (allowed && this->page() != page) overlays_.push_back(page);
    }
    void back() {
        if (!overlays_.empty()) overlays_.pop_back();
        else if (stage_ == Page::ChooseProduct || stage_ == Page::Ended) stage_ = Page::Home;
    }
    // Passengers speak one line at a time.
    void say(Cue cue) {
        if (now_ < speaksAgainAt_) return;
        speaksAgainAt_ = now_ + 5;
        said_ = std::string(ride_.who().name) + ": " + lineOf(ride_.who().voice, cue, random_);
        saidCue_ = cue;
        tell(Event::PassengerSpoke);
    }

    void start(Product product, const World& world) {
        if (stage_ != Page::ChooseProduct) return;
        if (product == Product::Premium && !record.hasPremium()) return tell(Event::PremiumLocked);
        product_ = product;
        shift_ = {};
        shift_.startedAt = world.seconds;
        warnedNobody_ = pausesAfter_ = false;
        tell(Event::WentOnline);
        beginLooking(world);
    }

    void beginLooking(const World& world) {
        stage_ = Page::Looking;
        hurried_ = false;
        nextRequestAt_ = world.seconds + averageWaitSeconds(demandAt(world.hour)) * waitFactor * random_.between(0.4, 1.6);
    }

    void look(const World& world) {
        if (coming_) {
            if (world.seconds >= coming_->showBy) show(world);
            return;
        }
        if (!hurried_ && isAtBusyArea(world.player, world.hour)) hurried_ = true, nextRequestAt_ = world.seconds + (nextRequestAt_ - world.seconds) / 2;
        if (world.seconds < nextRequestAt_) return;
        Coming coming{{}, world.seconds + kMeasureSeconds};
        if (makeBestRide(random_, {world.player, world.hour, product_, record.tier(), chances, recent_}, coming.ride)) {
            warnedNobody_ = false;
            coming_ = coming, askedFrom_ = world.player;
            return;
        }
        if (!std::exchange(warnedNobody_, true)) tell(Event::NobodyNear);
        beginLooking(world);
    }

    void show(const World& world) {
        ride_ = std::exchange(coming_, std::nullopt)->ride;
        recent_.add(ride_.pickup.at), recent_.add(ride_.dropoff.at);
        requestEnds_ = world.seconds + kRequestSeconds;
        shift_.requests++;
        overlays_.clear();
        stage_ = Page::Request;
        tell(Event::RequestArrived);
    }

    void accept(const World& world) {
        if (stage_ != Page::Request) return;
        record.accepted.add(1);
        shift_.accepted++;
        acceptedAt_ = world.seconds;
        dueAt_ = world.seconds + ride_.pickupSeconds;
        overlays_.clear();
        stage_ = Page::ToPickup;
        receipt_ = {};
        comfort_ = 1, rough_ = 0;
        pickupLate_ = 0, arrivedAt_ = 0;
        sawDetour_ = isImpatient_ = sawPolice_ = toldNoShow_ = toldWantsOut_ = saidHello_ = false;
        leavingSince_.reset(), nearest_.reset();
        said_.clear();
        chat_.begin();
        if (random_.chance(chances.firstText)) chat_.hear(Cue::FirstText, ride_, random_, world.seconds + random_.between(5.0, 12.0));
        tell(Event::RequestAccepted);
    }

    void refuse(const World& world, Event how) {
        record.accepted.add(0);
        tell(how);
        moveOn(world);
    }

    // The break that was asked for, or new requests.
    void moveOn(const World& world) {
        overlays_.clear();
        if (std::exchange(pausesAfter_, false)) stage_ = Page::Paused;
        else beginLooking(world);
    }

    void driveToPickup(const World& world) {
        if (world.passenger == Seat::Lost) return losePassenger(world);
        const double late = world.seconds - dueAt_;
        if (late > 0 && !std::exchange(isImpatient_, true)) chat_.hear(Cue::LateText, ride_, random_, world.seconds + random_.between(1.0, 5.0));
        if (late > kGivesUpAfter && !ride_.pickup.isNear(world.player)) return passengerGivesUp(world);
        if (!ride_.pickup.isNear(world.player)) return;
        if (!world.inCar) return warn(Event::NeedsCar);
        if (world.freeSeats < 1) return warn(Event::NeedsSeat);
        stage_ = Page::AtPickup;
        if (arrivedAt_ == 0) pickupLate_ = late, arrivedAt_ = world.seconds, tell(Event::ReachedPickup);
    }

    // The same word of advice only once in a while.
    void warn(Event event) {
        if (now_ < warnsAgainAt_) return;
        warnsAgainAt_ = now_ + 12;
        tell(event);
    }

    void passengerGivesUp(const World& world) {
        said_ = std::string(ride_.who().name) + ": " + lineOf(ride_.who().voice, Cue::GivesUp, random_);
        tell(Event::PassengerCancelled);
        closeRide(world);
        moveOn(world);
    }

    void waitAtPickup(const World& world) {
        if (world.passenger == Seat::Lost) return losePassenger(world);
        if (world.passenger == Seat::Inside && world.inCar) return beginTrip(world);
        if (flatDistance(world.player, ride_.pickup.at) > kLeftBehind && world.passenger != Seat::Boarding) {
            stage_ = Page::ToPickup;
            return;
        }
        if (mayLeaveNoShow(world) && !std::exchange(toldNoShow_, true)) tell(Event::PassengerNeverCame);
        if (!world.inCar) warn(Event::NeedsCar);
        else if (world.freeSeats < 1 && world.passenger == Seat::Waiting) warn(Event::NeedsSeat);
    }

    void beginTrip(const World& world) {
        overlays_.clear();
        stage_ = Page::OnTrip;
        dueAt_ = world.seconds + ride_.tripSeconds;
        speaksAgainAt_ = 0;
        wantedBefore_ = world.wanted, judgedAt_ = world.seconds;
        tell(Event::TripStarted);
    }

    void startByHand(const World& world) {
        if (stage_ != Page::AtPickup) return;
        if (world.passenger != Seat::Unknown) return tell(Event::PassengerNotIn);
        if (!ride_.pickup.isNear(world.player)) return tell(Event::TooFar);
        if (!world.standing) return tell(Event::StopFirst);
        if (ride_.comes) beginTrip(world);
        else tell(Event::PassengerNotIn);
    }

    void travel(const World& world) {
        const Seat who = world.passenger;
        if (who == Seat::Lost) return losePassenger(world);
        if (leavingSince_) {
            if (who == Seat::Out || who == Seat::Unknown || world.seconds - *leavingSince_ > kLeavingSeconds) finishTrip(world);
            return;
        }
        if (!std::exchange(saidHello_, true)) say(Cue::Hello);
        judge(world);
        if (wantsOut() && !std::exchange(toldWantsOut_, true)) speaksAgainAt_ = 0, say(Cue::WantsOut), tell(Event::PassengerWantsOut);
        // Of a passenger nobody can see the app only knows what the driver says, so such a trip ends on the phone.
        const bool isOver = ride_.dropoff.isNear(world.player) || wantsOut();
        if (isOver && world.inCar && world.standing && who == Seat::Inside) letOut(world);
    }

    void judge(const World& world) {
        if (world.wanted > wantedBefore_) {
            comfort_ = std::max(0.0, comfort_ - 0.12 * (world.wanted - wantedBefore_));
            sawPolice_ = true;
            say(Cue::Police);
        }
        wantedBefore_ = world.wanted;
        if (world.inCar && world.speed > kTooFast) {
            comfort_ = std::max(0.0, comfort_ - 0.01 * std::clamp(world.seconds - judgedAt_, 0.0, 1.0));
            say(Cue::Speeding);
        }
        judgedAt_ = world.seconds;
        if (world.roadLeft > 0) nearest_ = std::min(nearest_.value_or(world.roadLeft), world.roadLeft);
        if (nearest_ && world.roadLeft > *nearest_ + kDetour && !std::exchange(sawDetour_, true)) say(Cue::Detour);
    }

    void letOut(const World& world) {
        leavingSince_ = world.seconds;
        receipt_.isCutShort = !ride_.dropoff.isNear(world.player);
        speaksAgainAt_ = 0;
        if (!receipt_.isCutShort) say(comfort_ >= kShaken ? Cue::GoodBye : Cue::BadBye);
    }

    void endByHand(const World& world) {
        if (!onTrip() || leavingSince_) return;
        if (!ride_.dropoff.isNear(world.player) && !wantsOut()) return tell(Event::TooFar);
        if (!world.standing) return tell(Event::StopFirst);
        letOut(world);
    }

    void finishTrip(const World& world) {
        const double late = world.seconds - dueAt_;
        receipt_.miles = ride_.miles;
        receipt_.fare = ride_.fare, receipt_.surge = ride_.surgePay;
        if (receipt_.isCutShort) receipt_.fare = kLeastFare / 2, receipt_.surge = 0;
        const Fault fault = worstFault(late);
        receipt_.stars = starsFor(late);
        receipt_.tip = receipt_.stars == 5 ? ride_.tip : receipt_.stars == 4 ? ride_.tip / 50 * 25 : 0;
        receipt_.review = std::string("\"") + reviewFor(fault) + "\"";
        record.ratings.add(receipt_.stars);
        record.completed.add(1);
        record.lifetime++;
        record.today().trips++;
        shift_.trips++;
        if (receipt_.stars == 5 && random_.chance(chances.lateTip)) lateTips_.push_back({ride_.who().name, random_.between(4, 24) * 25, world.seconds + random_.between(60.0, 200.0)});
        pay(world);
        tell(Event::TripDone);
    }

    void pay(const World& world) {
        earn(receipt_.total());
        closeRide(world);
        overlays_.clear();
        paidAt_ = world.seconds;
        stage_ = Page::Paid;
    }

    void closeRide(const World& world) { shift_.activeSeconds += world.seconds - acceptedAt_, leavingSince_.reset(); }

    Fault worstFault(double late) const {
        if (receipt_.isCutShort) return Fault::CutShort;
        if (rough_ > 0.15) return Fault::Rough;
        if (sawPolice_) return Fault::Police;
        if (sawDetour_ && late > 0) return Fault::Detour;
        if (late > 60) return Fault::Slow;
        if (pickupLate_ > 45) return Fault::Late;
        return Fault::None;
    }

    int starsFor(double late) {
        if (receipt_.isCutShort) return 1;
        int stars = 5;
        if (comfort_ < kShaken) stars--;
        if (comfort_ < 0.6) stars--;
        if (comfort_ < 0.45) stars--;
        if (late > 60) stars--;
        if (pickupLate_ > 45) stars--;
        if (sawDetour_ && late > 0) stars--;
        if (stars == 5 && random_.chance(chances.pickyStar)) stars--;  // some people never give five
        return std::clamp(stars, 1, 5);
    }

    const char* reviewFor(Fault fault) {
        std::vector<const char*> fitting;
        for (const Review& review : kReviews)
            if (review.fault == fault) fitting.push_back(review.words);
        return fitting[static_cast<size_t>(random_.below(static_cast<int>(fitting.size())))];
    }

    // Nobody came: the ride counts as done, and the wait is paid.
    void leaveNoShow(const World& world) {
        if (!mayLeaveNoShow(world)) return;
        receipt_ = {};
        receipt_.isNoShow = true;
        receipt_.fare = kNoShowFee;
        receipt_.review = "Nobody came. RydeMe paid you for the wait.";
        record.completed.add(1);
        pay(world);
        tell(Event::NoShowPaid);
    }

    // The passenger is dead, has fled or was left behind.
    void losePassenger(const World& world) {
        if (onTrip()) record.ratings.add(1);
        record.completed.add(0);
        tell(Event::PassengerLost);
        closeRide(world);
        moveOn(world);
    }

    void cancel(const World& world) {
        if (!hasRide()) return;
        if (onTrip()) record.ratings.add(1);
        record.completed.add(0);
        tell(Event::RideCancelled);
        closeRide(world);
        moveOn(world);
    }

    void write(Topic topic, const World& world) {
        if (hasRide() && !onTrip()) chat_.write(topic, ride_, random_, world.seconds);
    }

    void earn(int cents) {
        record.earn(cents);
        if (online()) shift_.earned += cents;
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

    // Everything earned is paid out when the driver goes offline, free of charge.
    void end(const World& world) {
        if (stage_ != Page::Looking && stage_ != Page::Paused && stage_ != Page::Paid) return;
        overlays_.clear();
        coming_.reset();
        if (shift_.accepted) record.today().onlineSeconds += static_cast<int>(world.seconds - shift_.startedAt), record.today().activeSeconds += static_cast<int>(shift_.activeSeconds);
        stage_ = Page::Ended;
        payOut(0);
        tell(Event::WentOffline);
    }

    void instantPay(const World& world) {
        if (page() != Page::Earnings) return;
        if (record.lastInstantPayDay == world.day) return tell(Event::PaidOutToday);
        if (payOut(kInstantPayFee)) record.lastInstantPayDay = world.day;
        else tell(Event::NothingToPayOut);
    }

    bool payOut(int64_t fee) {
        deposited_ = record.payOutDollars(fee);
        if (deposited_ > 0) tell(Event::Deposited);
        return deposited_ > 0;
    }

    Random random_;
    Recent recent_;
    Page stage_ = Page::Home;
    std::vector<Page> overlays_;
    Product product_ = Product::Standard;
    Ride ride_;
    std::optional<Coming> coming_;
    Point askedFrom_;
    Shift shift_;
    Receipt receipt_;
    Chat chat_;
    std::vector<Event> events_;
    std::string said_;
    Cue saidCue_ = Cue::Hello;
    double now_ = 0, nextRequestAt_ = 0, requestEnds_ = 0, dueAt_ = 0, acceptedAt_ = 0, arrivedAt_ = 0, paidAt_ = 0, judgedAt_ = 0;
    double comfort_ = 1, rough_ = 0, pickupLate_ = 0, speaksAgainAt_ = 0, warnsAgainAt_ = 0;
    std::optional<double> leavingSince_;
    std::optional<float> nearest_;  // that the car has been to the end of the trip, along the road
    int wantedBefore_ = 0;
    int64_t deposited_ = 0;
    std::vector<LateTip> lateTips_;
    LateTip lastTip_;
    bool warnedNobody_ = false, wasRush_ = true, pausesAfter_ = false, hurried_ = false;
    bool sawDetour_ = false, isImpatient_ = false, sawPolice_ = false, toldNoShow_ = false, toldWantsOut_ = false, saidHello_ = false;
};

}  // namespace rydeme
