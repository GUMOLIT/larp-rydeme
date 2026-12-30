#pragma once
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../build/pages.h"
#include "road_book.h"
#include "rules/driver.h"

namespace rydeme {

// What the pages say about the world and the rules do not know.
struct Surroundings {
    std::string streetHere, pickupStreet, dropoffStreet;
    int hour = 12, minute = 0;
    int dueMinute = 0;  // of the day
    const RoadBook* roads = nullptr;
};

struct Button {
    std::string label;
    Action action;
    bool isPink;
};

struct View {
    pages::Shown page = pages::Shown::Home;
    std::array<std::string, pages::kTextCount> texts;
    std::array<bool, pages::kSwitchCount> switches{};
    std::array<float, pages::kSizeCount> sizes{};
    std::array<Pixel, pages::kPlaceCount> places{};
    std::vector<Button> buttons;

    std::string& text(pages::Text which) { return texts[static_cast<size_t>(which)]; }
    bool& on(pages::Switch which) { return switches[static_cast<size_t>(which)]; }
    bool on(pages::Switch which) const { return switches[static_cast<size_t>(which)]; }
    Pixel& place(pages::Place which, size_t index = 0) { return places[static_cast<size_t>(which) + index]; }
    float& size(pages::Size which) { return sizes[static_cast<size_t>(which)]; }
};

inline constexpr float kBarWidth = 784;

inline std::string dollars(int64_t cents) {
    char digits[24];
    std::snprintf(digits, sizeof(digits), "%lld", static_cast<long long>(cents / 100));
    std::string whole = digits;
    for (int at = static_cast<int>(whole.size()) - 3; at > 0; at -= 3) whole.insert(static_cast<size_t>(at), ",");
    char rest[8];
    std::snprintf(rest, sizeof(rest), ".%02d", static_cast<int>(cents % 100));
    return "$" + whole + rest;
}

inline std::string wholeDollars(int64_t amount) {
    const std::string text = dollars(amount * 100);
    return text.substr(0, text.size() - 3);
}

inline std::string percent(int value) { return std::to_string(value) + "%"; }
inline std::string plural(int count, const char* one, const char* many) { return std::to_string(count) + " " + (count == 1 ? one : many); }

inline std::string miles(float value) {
    char text[24];
    std::snprintf(text, sizeof(text), "%.1f mi", static_cast<double>(value));
    return text;
}

inline std::string clock(int minutesOfDay) {
    const int m = ((minutesOfDay % 1440) + 1440) % 1440, hour = m / 60;
    char text[24];
    std::snprintf(text, sizeof(text), "%d:%02d %s", hour % 12 == 0 ? 12 : hour % 12, m % 60, hour < 12 ? "AM" : "PM");
    return text;
}

inline std::string countdown(double seconds) {
    const int left = static_cast<int>(std::ceil(seconds));
    char text[24];
    std::snprintf(text, sizeof(text), "%d:%02d", left / 60, left % 60);
    return text;
}

inline std::string duration(double seconds) {
    const int minutes = static_cast<int>(seconds / 60);
    return minutes < 60 ? std::to_string(minutes) + " min" : std::to_string(minutes / 60) + " hr " + std::to_string(minutes % 60) + " min";
}

inline std::string stars(int hundredths) {
    char text[16];
    std::snprintf(text, sizeof(text), "%d.%02d", hundredths / 100, hundredths % 100);
    return text;
}

inline std::string tierNeeds(const Record& record) {
    if (record.lifetime < kTripsToALevel) return plural(kTripsToALevel - record.lifetime, "more trip", "more trips") + " to get a level";
    for (const Level& level : kLevels) {
        if (level.tier <= record.tier()) continue;
        const std::string needs = std::string(level.name) + " needs ";
        if (record.hundredths() < level.rating) return needs + "a " + stars(level.rating) + " rating";
        if (record.completed.percent() < level.completion) return needs + percent(level.completion) + " completion";
        return needs + percent(level.acceptance) + " acceptance";
    }
    return "You see the best rides first";
}

inline std::string premiumNeeds(const Record& record) {
    if (record.hasPremium()) return "Unlocked";
    if (record.lifetime < kTripsToPremium) return "Unlocks after " + plural(kTripsToPremium - record.lifetime, "more trip", "more trips");
    return "Needs a " + stars(kPremiumRating) + " rating";
}

inline const char* tierName(Tier tier) {
    switch (tier) {
        case Tier::Diamond: return "Diamond driver";
        case Tier::Gold: return "Gold driver";
        case Tier::Silver: return "Silver driver";
        default: return "RydeMe driver";
    }
}

class Painter {
public:
    Painter(const Driver& driver, const World& world, const Surroundings& around) : driver_(driver), world_(world), around_(around) {}

    View paint() {
        view_.page = static_cast<pages::Shown>(driver_.page());
        zone(), shift(), money(), rates(), history(), map();
        if (driver_.stage() == Page::Request || driver_.hasRide()) request(), ride(), meeting(), chat();
        view_.size(Size::Countdown) = static_cast<float>(driver_.requestSecondsLeft(world_) / Driver::kRequestSeconds) * kBarWidth;
        view_.buttons = buttons();
        view_.on(Switch::BackInside) = driver_.backStaysInApp();
        view_.on(Switch::BackOutside) = !driver_.backStaysInApp();
        return view_;
    }

private:
    using Text = pages::Text;
    using Switch = pages::Switch;
    using Size = pages::Size;
    using Place = pages::Place;

    std::string& text(Text which) { return view_.text(which); }

    void zone() {
        const Demand demand = demandAt(world_.hour);
        const bool people = isAnyoneNear(world_.player), isAtOne = isAtBusyArea(world_.player, world_.hour);
        const int surge = surgeAt(world_.player, world_.hour);
        text(Text::Zone) = around_.streetHere.empty() ? "Leonida" : around_.streetHere;
        text(Text::Busy) = !people ? "Nobody here" : demand == Demand::VeryBusy ? "Very busy" : demand == Demand::Busy ? "Busy" : "Quiet";
        text(Text::Headline) = !people                     ? "Drive to a busier part of town"
                               : demand == Demand::VeryBusy ? "Everybody needs a ride right now"
                               : demand == Demand::Busy     ? "Requests are coming in steadily"
                                                            : "It's quiet, requests take longer";
        text(Text::Wait) = !people ? "Too far out" : "About " + std::to_string(static_cast<int>(averageWaitSeconds(demand) / (isAtOne ? 2 : 1))) + " sec";
        text(Text::Surge) = surge ? "Surge +" + percent(surge) : "No surge";
        if (const std::vector<int> busy = busyAreas(world_.player, world_.hour); !busy.empty()) {
            const Venue& venue = kVenues[static_cast<size_t>(busy.front())];
            const std::string away = miles(streetMiles(world_.player, venue.at));
            text(Text::AreaWords) = isAtOne ? "You're in a busy area" : "Nearest busy area";
            text(Text::AreaName) = venue.name;
            text(Text::AreaAway) = isAtOne ? "Half the usual wait" : away + ", +20% surge";
            text(Text::AreaLine) = isAtOne ? "Busy area: half the wait, +20%" : std::string("Busy: ") + venue.name + ", " + away + " away";
        }
        text(Text::StandardLine) = surge ? "Surge +" + percent(surge) + " right now" : "No surge right now";
        text(Text::PremiumLine) = "Premium: " + premiumNeeds(driver_.record);
        text(Text::Looking) = people ? "Finding rides..." : "Nobody nearby";
        text(Text::LookingHint) = people ? "You can put the phone away. It buzzes when someone needs a ride." : "Drive towards town. Requests start once there are people around.";
    }

    void shift() {
        const Shift& s = driver_.shift();
        text(Text::ShiftEarned) = dollars(s.earned);
        text(Text::ShiftTrips) = std::to_string(s.trips);
        text(Text::ShiftAccepted) = std::to_string(s.accepted) + " of " + std::to_string(s.requests);
        text(Text::ShiftTime) = duration(world_.seconds - s.startedAt);
        text(Text::ShiftActive) = duration(s.activeSeconds);
        text(Text::ShiftLine) = plural(s.trips, "trip", "trips") + ", " + dollars(s.earned) + " this shift";
        const int64_t paid = driver_.deposited();
        text(Text::Deposit) = paid > 0 ? wholeDollars(paid) + " is yours to spend. " + dollars(driver_.record.balance) + " stays in the app until next time."
                                       : "Nothing to pay out this time. " + dollars(driver_.record.balance) + " stays in the app.";
        text(Text::Reminder) = driver_.record.remindOfRush ? "RydeMe will tell you when a rush hour begins." : "";
    }

    static std::string placeOf(const Stop& stop, const std::string& street) {
        if (stop.name) return stop.name;
        if (street.empty()) return "See the map";
        return stop.kind == Kind::Door ? std::to_string(stop.number) + " " + street : street;
    }

    void request() {
        const Ride& r = driver_.ride();
        const std::string tier = tierName(driver_.record.tier());
        text(Text::Passenger) = r.who().name;
        text(Text::PassengerRating) = stars(r.who().rating) + " stars";
        text(Text::RequestPay) = dollars(r.pay());
        text(Text::RequestNote) = std::string(r.product == Product::Premium ? "Premium Ryde" : "Standard Ryde") + (r.surge ? ", surge +" + percent(r.surge) + " included" : "");
        view_.on(Switch::HasBadge) = r.isPriority;
        text(Text::RequestBadge) = tier.substr(0, tier.find(" driver")) + " priority";
        text(Text::RequestPickup) = miles(r.milesAway) + " away";
        text(Text::RequestPickupPlace) = placeOf(r.pickup, around_.pickupStreet);
        text(Text::RequestDropoff) = miles(r.miles) + " trip, " + std::to_string(r.minutes) + " min";
        text(Text::RequestDropoffPlace) = placeOf(r.dropoff, around_.dropoffStreet);
    }

    void ride() {
        const Ride& r = driver_.ride();
        const bool onTrip = driver_.onTrip();
        const double left = driver_.secondsUntilLate(world_);
        text(Text::Place) = onTrip ? placeOf(r.dropoff, around_.dropoffStreet) : placeOf(r.pickup, around_.pickupStreet);
        text(Text::PlaceHint) = onTrip ? (driver_.wantsOut() ? "Your passenger wants out. Stop the car." : "Stop there, and your passenger gets out")
                                : r.pickup.kind == Kind::Door ? "They walk to your car from the front door" : "They wait at the curb";
        view_.on(Switch::Late) = left < 0;
        text(Text::Deadline) = (left < 0 ? "Late, due " : onTrip ? "Arrive by " : "Pick up by ") + clock(around_.dueMinute);
        Point target;
        if (driver_.target(target)) {
            const float away = flatDistance(world_.player, target);
            text(Text::Away) = away < 160 ? std::to_string(static_cast<int>(away * 3.28f)) + " ft away" : miles(streetMiles(world_.player, target)) + " away";
        }
        text(Text::TripFare) = dollars(r.pay());
        text(Text::TripMiles) = miles(r.miles);
        const double comfort = driver_.comfort();
        text(Text::Comfort) = comfort >= 0.95 ? "Relaxed" : comfort >= Driver::kShaken ? "Fine" : comfort >= 0.6 ? "Nervous" : comfort >= Driver::kFedUp ? "Scared" : "Wants out";
        view_.size(Size::ComfortBar) = static_cast<float>(std::max(0.02, comfort)) * kBarWidth;
        view_.on(Switch::Shaken) = comfort < Driver::kShaken;
        text(Text::Said) = driver_.said().empty() ? "Your passenger is looking at their phone." : driver_.said();
    }

    void meeting() {
        const std::string passenger = driver_.ride().who().name;
        const auto say = [&](const std::string& title, const std::string& words) { text(Text::MeetingTitle) = title, text(Text::MeetingWords) = words; };
        const Seat who = world_.passenger;
        const bool isAlone = driver_.stage() == Page::AtPickup && (who == Seat::NotHere || (who == Seat::Unknown && !driver_.ride().comes));
        view_.on(Switch::Waits) = isAlone && !driver_.mayLeaveNoShow(world_);
        view_.size(Size::Wait) = static_cast<float>(driver_.noShowSecondsLeft(world_) / Driver::kNoShowSeconds) * (kBarWidth - 120);
        if (driver_.mayLeaveNoShow(world_)) say("Nobody came", "Leave now and get " + dollars(Driver::kNoShowFee) + " for the wait.");
        else if (isAlone) say("Waiting for " + passenger, "If nobody comes, you are paid for the wait.");
        else if (!world_.inCar) say("Get back in", "Your passenger needs a car.");
        else if (who == Seat::Boarding) say(passenger + " is getting in", "Wait until the door is closed.");
        else if (world_.freeSeats < 1) say("No free seat", "Get a car with room for a passenger.");
        else if (!world_.standing) say("Stop the car", "Your passenger gets in when it stands.");
        else if (who == Seat::Unknown) say("Is " + passenger + " in?", "Start the trip.");
        else say(passenger + " sees you", "They are coming to the car.");
    }

    void chat() {
        const std::vector<ChatLine>& lines = driver_.chat().lines();
        for (size_t row = 0; row < Chat::kLinesKept; row++) {
            const bool isShown = row < lines.size();
            view_.on(at(Switch::Chat0Mine, row * 2)) = isShown && lines[row].isMine;
            view_.on(at(Switch::Chat0Theirs, row * 2)) = isShown && !lines[row].isMine;
            text(at(Text::Chat0, row)) = isShown ? lines[row].words : "";
        }
        view_.on(Switch::ChatEmpty) = lines.empty();
        text(Text::ChatLast) = lines.empty() ? "No messages. " + std::string(driver_.ride().who().name) + " can see your car on the map."
                               : lines.back().isMine ? "You: " + lines.back().words : "\"" + lines.back().words + "\"";
    }

    void money() {
        const Record& r = driver_.record;
        const Receipt& paid = driver_.receipt();
        text(Text::Week) = dollars(r.week);
        text(Text::Balance) = dollars(r.balance);
        text(Text::AllTime) = dollars(r.earned);
        text(Text::Lifetime) = std::to_string(r.lifetime);
        text(Text::InstantPay) = r.lastInstantPayDay == world_.day ? "Used today. Come back tomorrow, or go offline to be paid free of charge."
                                                                   : "Get your balance now for $1.99, once a day. Free when you go offline.";
        text(Text::PaidTitle) = paid.isNoShow ? "No-show" : paid.isCutShort ? "Trip cut short" : "Trip complete!";
        text(Text::PaidTotal) = dollars(paid.total());
        text(Text::PaidLine) = paid.isNoShow ? "Paid for the wait" : std::string(driver_.ride().who().name) + ", " + miles(paid.miles);
        text(Text::PaidFareWords) = paid.isNoShow ? "No-show fee" : "Fare";
        text(Text::PaidSurgeWords) = paid.surge ? "Surge +" + percent(driver_.ride().surge) : "Surge";
        text(Text::PaidFare) = dollars(paid.fare);
        text(Text::PaidSurge) = dollars(paid.surge);
        text(Text::PaidTip) = dollars(paid.tip);
        text(Text::Stars) = paid.isNoShow ? "No rating" : plural(paid.stars, "star", "stars");
        text(Text::Review) = paid.review;
    }

    static int with(LastHundred rate, int value) { return rate.add(value), rate.percent(); }

    void rates() {
        const Record& r = driver_.record;
        const std::string completion = percent(with(r.completed, 0));
        text(Text::Rating) = stars(r.hundredths());
        text(Text::Acceptance) = percent(r.accepted.percent());
        text(Text::Completion) = percent(r.completed.percent());
        text(Text::AcceptanceAfter) = percent(with(r.accepted, 0));
        text(Text::CompletionAfter) = completion;
        text(Text::DeclineWords) = "Your acceptance rate counts your last 100 requests. The request keeps running while you think.";
        text(Text::CancelWords) = driver_.onTrip() ? "Your passenger gets out right here and gives you one star. Your completion rate goes to " + completion + "."
                                                   : "Your completion rate goes to " + completion + ". RydeMe bans drivers who stay under 80%.";
        text(Text::AfterThis) = driver_.pausesAfter() ? "You take a break after this ride. No new requests until you resume." : "New requests go on after this ride.";
        text(Text::Tier) = tierName(r.tier());
        text(Text::TierHint) = r.atRisk() ? "Shape up, or RydeMe bans you." : tierNeeds(r);
        view_.on(Switch::AtRisk) = r.atRisk();
    }

    void history() {
        constexpr const char* kWeekdays[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
        const std::vector<Workday>& days = driver_.record.days;
        int64_t most = 1;
        for (const Workday& day : days) most = std::max(most, day.earned);
        for (size_t row = 0; row < Record::kDaysKept; row++) {
            const bool isShown = row < days.size();
            view_.on(at(Switch::Day0Shown, row)) = isShown;
            if (!isShown) continue;
            const Workday& day = days[days.size() - 1 - row];
            text(at(Text::Day0, row * 3)) = day.day == world_.day ? "Today" : kWeekdays[std::clamp(day.weekday, 0, 6)];
            text(at(Text::Day0Work, row * 3)) = plural(day.trips, "trip", "trips") + ", " + duration(day.activeSeconds);
            text(at(Text::Day0Pay, row * 3)) = dollars(day.earned);
            view_.size(at(Size::Day0Bar, row)) = std::max(0.02f, static_cast<float>(day.earned) / static_cast<float>(most)) * kBarWidth;
        }
        const LateTip& tip = driver_.lastTip();
        text(Text::LastTip) = days.empty() ? "Your trips show up here, day by day."
                              : tip.cents  ? tip.from + " added a " + dollars(tip.cents) + " tip after the trip."
                                           : "Some passengers add a tip after the trip.";
    }
    // Slots of a list follow each other in the order the pages use them.
    template <typename Name>
    static Name at(Name first, size_t row) { return static_cast<Name>(static_cast<size_t>(first) + row); }

    static bool hasMap(Page page) {
        return page == Page::Home || page == Page::Looking || page == Page::Request || page == Page::ToPickup || page == Page::OnTrip;
    }

    void map() {
        view_.on(Switch::Map) = around_.roads && hasMap(driver_.page());
        if (!view_.on(Switch::Map)) return;
        const Page page = driver_.page();
        const bool isRequest = page == Page::Request, isDriven = page == Page::ToPickup || page == Page::OnTrip;
        const Road first = page == Page::OnTrip ? Road{} : around_.roads->road(Leg::ToPickup);
        const Road second = isRequest || page == Page::OnTrip ? around_.roads->road(Leg::ToDropoff) : Road{};
        const std::vector<int> busy = isRequest || isDriven ? std::vector<int>{} : busyAreas(world_.player, world_.hour);

        Bounds bounds;
        bounds.add(first), bounds.add(second);
        if (first.empty() && second.empty()) bounds.add(world_.player);
        constexpr Area kUnderPills{80, 220, 784, 440}, kRequest{80, 60, 784, 400}, kTrip{80, 60, 784, 360};
        const Projection on(bounds, isRequest ? kRequest : isDriven ? kTrip : kUnderPills);

        draw(on, first, Place::ToPickup0, pages::kToPickupCount, !isRequest);
        draw(on, second, Place::ToDropoff0, pages::kToDropoffCount, isDriven);
        constexpr size_t kPerStreet = pages::kStreetCount / kStreets;
        for (size_t i = 0; i < kStreets; i++)
            draw(on, around_.roads->road(static_cast<Leg>(static_cast<size_t>(Leg::Street0) + i)), static_cast<Place>(static_cast<size_t>(Place::Street0) + i * kPerStreet), kPerStreet, false);
        for (size_t i = 0; i < busy.size(); i++) view_.place(Place::Area0, i) = on.at(kVenues[static_cast<size_t>(busy[i])].at);
        if (isRequest || page == Page::ToPickup) view_.place(Place::Pickup) = on.at(driver_.ride().pickup.at);
        if (isRequest || page == Page::OnTrip) view_.place(Place::Dropoff) = on.at(driver_.ride().dropoff.at);
        view_.place(Place::Driver) = on.at(isRequest ? driver_.askedFrom() : world_.player);
    }

    // A driven road is drawn only from where the driver is.
    void draw(const Projection& on, const Road& road, pages::Place first, size_t count, bool isDriven) {
        if (road.size() < 2) return;
        const Road points = evenly(road, count);
        for (size_t i = isDriven ? nearestOn(points, world_.player) : 0; i < points.size(); i++) view_.place(first, i) = on.at(points[i]);
    }

    std::vector<Button> buttons() const {
        constexpr bool kPink = true, kPlain = false;
        const Button reminder{driver_.record.remindOfRush ? "Stop rush hour reminders" : "Remind me at rush hour", Action::RemindOfRush, kPlain};
        const Button busy{"Directions to busy area", Action::ToBusyArea, kPlain}, directions{"Directions", Action::Directions, kPink};
        const Button help{"Help", Action::OpenHelp, kPlain}, message{"Message", Action::OpenMessages, kPlain}, back{"Back", Action::Back, kPlain};
        switch (driver_.page()) {
            case Page::Home: return {{"Go online", Action::GoOnline, kPink}, busy, {"Earnings", Action::OpenEarnings, kPlain}, {"Ratings", Action::OpenRatings, kPlain}};
            case Page::ChooseProduct: return {{"Standard", Action::Standard, kPink}, {"Premium", Action::Premium, kPlain}};
            case Page::Looking: return {busy, {"Pause requests", Action::Pause, kPlain}, {"Earnings", Action::OpenEarnings, kPlain}, {"Go offline", Action::GoOffline, kPlain}};
            case Page::Paused: return {{"Resume", Action::Resume, kPink}, reminder, {"Go offline", Action::GoOffline, kPlain}};
            case Page::Request: return {{"Accept  " + countdown(driver_.requestSecondsLeft(world_)), Action::Accept, kPink}, {"Decline", Action::Decline, kPlain}};
            case Page::ConfirmDecline: return {{"Decline ride", Action::ReallyDecline, kPink}, {"Keep request", Action::KeepRequest, kPlain}};
            case Page::ToPickup: return {directions, message, help};
            case Page::AtPickup:
                if (driver_.mayLeaveNoShow(world_)) return {{"Leave, get " + dollars(Driver::kNoShowFee), Action::NoShow, kPink}, message, help};
                if (world_.passenger == Seat::Unknown) return {{"Start trip", Action::StartTrip, kPink}, message, help};
                return {{"Say you're here", Action::SayHere, kPink}, message, help};
            case Page::OnTrip:
                if (driver_.ride().dropoff.isNear(world_.player) || driver_.wantsOut()) return {{"End trip", Action::EndTrip, kPink}, help};
                return {directions, help};
            case Page::HelpPage:
                return {driver_.onTrip() ? directions : message, {driver_.pausesAfter() ? "Keep getting requests" : "Take a break after this ride", Action::PauseAfter, kPlain},
                        {"Cancel ride", Action::Cancel, kPlain}, back};
            case Page::Messages:
                return {driver_.stage() == Page::AtPickup ? Button{"I'm here", Action::SayHere, kPlain} : Button{"On my way", Action::SayOnMyWay, kPlain},
                        {"Where are you?", Action::AskWhere, kPlain}, {"Call", Action::CallPassenger, kPlain}, back};
            case Page::ConfirmCancel: return {{"Cancel ride", Action::ReallyCancel, kPink}, {"Keep ride", Action::KeepRide, kPlain}};
            case Page::Paid: return {{driver_.pausesAfter() ? "Take a break" : "Keep driving", Action::KeepDriving, kPink}, {"Go offline", Action::GoOffline, kPlain}};
            case Page::Ended: return {{"Done", Action::CloseSummary, kPink}, reminder};
            case Page::Earnings: {
                const int64_t out = std::max<int64_t>(0, (driver_.record.balance - Driver::kInstantPayFee) / 100);
                return {{out ? "Cash out " + wholeDollars(out) : "Nothing to cash out", Action::InstantPay, out > 0}, {"Last days", Action::OpenHistory, kPlain}, back};
            }
            case Page::History:
            case Page::Ratings: return {back};
        }
        return {};
    }

    const Driver& driver_;
    const World& world_;
    const Surroundings& around_;
    View view_;
};

inline View paint(const Driver& driver, const World& world, const Surroundings& around) { return Painter(driver, world, around).paint(); }

}  // namespace rydeme
