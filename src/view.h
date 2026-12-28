#pragma once
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "../build/pages.h"
#include "road_book.h"
#include "rules/driver.h"

namespace hotbox {

// What the pages say about the world and the rules do not know.
struct Surroundings {
    std::string streetHere, storeStreet, doorStreet;
    int hour = 12, minute = 0;
    int dueMinute = 0;  // of the day
    const RoadBook* roads = nullptr;
};

struct Button {
    std::string label;
    Action action;
    bool red;
    bool isQuiet = false;  // words alone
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

// A PIN as people say it: digit by digit.
inline std::string spaced(int pin) {
    std::string words;
    for (const char digit : std::to_string(pin)) words += words.empty() ? std::string(1, digit) : std::string(" ") + digit;
    return words;
}

inline std::string tierNeeds(const Record& record) {
    if (record.lifetime < kDeliveriesToALevel) return plural(kDeliveriesToALevel - record.lifetime, "more delivery", "more deliveries") + " to get a level";
    for (const Level& level : kLevels) {
        if (level.tier <= record.tier()) continue;
        const std::string needs = std::string(level.name) + " needs ";
        if (record.completed.percent() < level.completion) return needs + percent(level.completion) + " completion";
        if (record.accepted.percent() < level.acceptance) return needs + percent(level.acceptance) + " acceptance";
        return needs + percent(level.onTime) + " on time";
    }
    return "You see high-paying offers first";
}

inline const char* tierName(Tier tier) {
    switch (tier) {
        case Tier::RedHot: return "Red Hot driver";
        case Tier::Hot: return "Hot driver";
        case Tier::Warm: return "Warm driver";
        default: return "Hotbox driver";
    }
}

class Painter {
public:
    Painter(const Driver& driver, const World& world, const Surroundings& around) : driver_(driver), world_(world), around_(around) {}

    View paint() {
        view_.page = static_cast<pages::Shown>(driver_.page());
        zone(), shift(), order(), money(), rates(), history(), bars(), map();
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
        const bool stores = !storesNear(world_.player).empty();
        text(Text::Zone) = around_.streetHere.empty() ? "Leonida" : around_.streetHere;
        text(Text::Busy) = !stores ? "No stores" : demand == Demand::VeryBusy ? "Very Busy" : demand == Demand::Busy ? "Busy" : "Not busy";
        view_.on(Switch::VeryBusy) = stores && demand == Demand::VeryBusy;
        text(Text::Headline) = !stores                     ? "Drive to a busier part of town"
                               : demand == Demand::VeryBusy ? "Stay busy with lots of offers"
                               : demand == Demand::Busy     ? "Offers are coming in steadily"
                                                            : "It's quiet, offers take longer";
        const bool isAtOne = isAtHotspot(world_.player, world_.hour);
        text(Text::Wait) = !stores ? "Too far out" : "About " + std::to_string(static_cast<int>(averageWaitSeconds(demand) / (isAtOne ? 2 : 1))) + " sec";
        if (const std::vector<int> hot = hotspots(world_.player, world_.hour); !hot.empty()) {
            const Merchant& shop = kMerchants[static_cast<size_t>(hot.front())];
            const std::string away = miles(streetMiles(world_.player, shop.inside()));
            text(Text::HotspotWords) = isAtOne ? "You're at a hotspot" : "Nearest hotspot";
            text(Text::HotspotName) = shop.name;
            text(Text::HotspotAway) = isAtOne ? "Half the usual wait" : away + ", half the wait";
            text(Text::HotspotLine) = isAtOne ? "You're at a hotspot: half the wait" : std::string("Hotspot: ") + shop.name + ", " + away + " away";
        }
        const int peak = peakPayCents(world_.hour);
        text(Text::ByOffer) = peak ? "+" + dollars(peak) + " peak pay right now" : "No peak pay right now";
        text(Text::ByTime) = dollars(kHourlyCents + peak) + " per hour + tips";
        text(Text::Looking) = stores ? "Looking for offers..." : "No stores nearby";
        text(Text::LookingHint) = stores ? "You can put the phone away. It buzzes when an order comes in." : "Drive towards town. Offers start once a restaurant is close.";
    }

    void shift() {
        const Shift& s = driver_.shift();
        text(Text::ShiftEarned) = dollars(s.earned);
        text(Text::ShiftDeliveries) = std::to_string(s.delivered);
        text(Text::ShiftAcceptance) = std::to_string(s.accepted) + " of " + std::to_string(s.offers);
        text(Text::ShiftTime) = duration(world_.seconds - s.startedAt);
        text(Text::ShiftActive) = duration(s.activeSeconds);
        text(Text::ShiftLine) = plural(s.delivered, "delivery", "deliveries") + ", " + dollars(s.earned) + " this shift";
        const int64_t paid = driver_.deposited();
        text(Text::Deposit) = paid > 0 ? wholeDollars(paid) + " is yours to spend. " + dollars(driver_.record.balance) + " stays in the app until next time."
                                       : "Nothing to pay out this time. " + dollars(driver_.record.balance) + " stays in the app.";
    }

    static int itemsOf(const Offer& o) {
        size_t items = o.dishes.size();
        for (const Drop& drop : o.later) items += drop.dishes.size();
        return static_cast<int>(items);
    }
    static std::string namesOf(const Offer& o) { return std::string(o.who().name) + (o.later.empty() ? "" : std::string(" + ") + o.later.front().who().name); }

    // An offer that waits for an answer.
    void offered(const Offer& o) {
        if (o.dishes.empty()) return;
        const bool byTime = o.hourly > 0, isAddOn = driver_.extra() != nullptr;
        text(Text::OfferPay) = byTime ? "Earn by Time" : dollars(o.guaranteed()) + (o.mayBeHigher() ? "+" : "");
        text(Text::OfferPayNote) = byTime ? dollars(o.hourly + o.hourlyPeak) + "/hr while you deliver, plus tips"
                                   : o.mayBeHigher() ? "Guaranteed (incl. tips), may be higher" : "Guaranteed (incl. tips)";
        text(Text::OfferTrip) = (isAddOn ? "+" : "") + miles(o.miles) + "  -  " + (isAddOn ? "after this order" : "by " + clock(around_.dueMinute));
        const std::string tier = tierName(driver_.record.tier());
        view_.on(Switch::HasBadge) = o.isPriority || isAddOn;
        text(Text::OfferBadge) = isAddOn ? "Add to your route" : tier.substr(0, tier.find(" driver")) + " priority";
        text(Text::OfferStore) = o.shop().name;
        text(Text::OfferItems) = "Pickup, " + plural(itemsOf(o), "item", "items");
        text(Text::OfferDropoffTitle) = o.later.empty() ? "Customer dropoff" : "2 customer dropoffs";
        text(Text::OfferDropoff) = o.later.empty() ? handoffWords(o, !o.note().inPerson) : miles(streetMiles(o.door, o.later.front().door)) + " apart, one bag each";
        text(Text::AddOnWords) = isAddOn ? "Saying no doesn't change this order." : "";
    }

    void order() {
        offered(driver_.asked());
        const Offer& o = driver_.offer();
        if (o.dishes.empty()) return;
        text(Text::Names) = namesOf(o);
        const int items = itemsOf(o);
        text(Text::Customer) = o.who().name;
        text(Text::ItemCount) = plural(items, "item", "items");
        text(Text::StoreName) = o.shop().name;
        text(Text::StorePlace) = around_.storeStreet.empty() ? "See the map" : around_.storeStreet;
        text(Text::DoorPlace) = around_.doorStreet.empty() ? "See the map" : o.onCorner() ? around_.doorStreet : std::to_string(o.houseNumber) + " " + around_.doorStreet;
        text(Text::StoreTip) = storeTip();
        text(Text::Handoff) = handoffWords(o, isLeft());
        text(Text::Note) = std::string("\"") + o.note().text + "\"";
        text(Text::PhotoHint) = driver_.photoTaken() ? "Photo sent to the customer"
                                : driver_.meeting().isOver() ? "Nobody came. Leave it here and show the bag." : "Show the bag where you left it";

        const double left = driver_.secondsUntilLate(world_);
        text(Text::Deadline) = (left >= 0 ? "Deliver by " : "Late, due ") + clock(around_.dueMinute);
        view_.on(Switch::Late) = left < 0;
        Point target;
        if (driver_.target(target)) {
            const float away = flatDistance(world_.player, target);
            text(Text::Away) = away < 160 ? std::to_string(static_cast<int>(away * 3.28f)) + " ft away" : miles(streetMiles(world_.player, target)) + " away";
        }

        constexpr Text kDishes[] = {Text::Dish0, Text::Dish1, Text::Dish2, Text::Dish3};
        constexpr Switch kListed[] = {Switch::Dish0, Switch::Dish1, Switch::Dish2, Switch::Dish3};
        constexpr Switch kPacked[] = {Switch::Dish0Packed, Switch::Dish1Packed, Switch::Dish2Packed, Switch::Dish3Packed};
        std::vector<int> dishes = o.dishes;
        for (const Drop& drop : o.later) dishes.insert(dishes.end(), drop.dishes.begin(), drop.dishes.end());
        for (int i = 0; i < 4; i++) {
            const bool listed = i < items;
            view_.on(kListed[i]) = listed;
            view_.on(kPacked[i]) = listed && driver_.orderReady();
            if (listed) text(kDishes[i]) = std::string("1x  ") + menuOf(o.shop().food).dishes[dishes[static_cast<size_t>(i)]];
            if (i == 3 && items > 4) text(kDishes[i]) = "and " + std::to_string(items - 3) + " more";
        }
        view_.on(Switch::Ready) = driver_.orderReady();
        text(Text::Kitchen) = driver_.orderReady() ? "Ready, bag is sealed" : "Still being prepared";
        view_.on(Switch::NeedsPhoto) = isLeft(), view_.on(Switch::NeedsCustomer) = !isLeft();
        meeting(o.who().name), chat(), help(o);
    }

    void meeting(const std::string& customer) {
        const Meeting& m = driver_.meeting();
        const bool isWaiting = driver_.isHandedOver() && !m.isHere() && m.isAnnounced();
        view_.on(Switch::WaitsForCustomer) = isWaiting;
        view_.size(Size::Wait) = static_cast<float>(m.secondsLeft(world_.seconds) / Meeting::kWaits) * (kBarWidth - 120);
        text(Text::PinWords) = customer + " told you four digits as you handed over the order. Which ones?";
        const auto say = [&](const std::string& title, const std::string& words) { text(Text::MeetingTitle) = title, text(Text::MeetingWords) = words; };
        if (driver_.isKept()) say("Nobody came", "Support pays you in full, and the food is yours.");
        else if (isWaiting) say("Waiting for " + customer, "If nobody comes, support sorts it out with you.");
        else if (!m.isHere()) say("Nobody here yet", "Tell " + customer + " that you're here.");
        else if (world_.bag == Bag::Given) say("Order handed over", m.needsPin() ? "Now enter the PIN they told you." : "Complete the delivery.");
        else say(customer + (m.isLate() ? " is coming out" : " is waiting"), m.needsPin() ? "They'll tell you a PIN when you hand over the order." : "Hand them the order.");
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
    }

    void help(const Offer& o) {
        const std::string rate = percent(with(driver_.record.completed, 0));
        text(Text::HelpOrder) = std::string(o.shop().name) + " for " + o.who().name;
        text(Text::LeaveTitle) = driver_.hasFood() ? "If you cancel now" : "If you unassign now";
        text(Text::LeaveWords) = driver_.isRuined() ? "The food is ruined, so support cancels the order. You keep the base pay and your rates."
                                                    : "Your completion rate goes to " + rate + ". Hotbox drivers must stay at 90% or more.";
        text(Text::AfterThis) = driver_.pausesAfter() ? "You take a break after this order. No new offers until you resume." : "New offers go on after this order.";
    }

    void money() {
        const Record& r = driver_.record;
        const Receipt& paid = driver_.receipt();
        text(Text::Week) = dollars(r.week);
        text(Text::Balance) = dollars(r.balance);
        text(Text::AllTime) = dollars(r.earned);
        text(Text::Lifetime) = std::to_string(r.lifetime);
        text(Text::FastPay) = r.lastFastPayDay == world_.day ? "Used today. Come back tomorrow, or go offline to be paid free of charge."
                                                             : "Get your balance now for $1.99, once a day. Free when you go offline.";
        text(Text::PaidTotal) = dollars(paid.total());
        text(Text::PaidTime) = paid.onTime ? "Delivered on time" : "Delivered late";
        const Offer& o = driver_.offer();  // that was just paid
        const auto worked = [&](const char* what, int hourly) { return std::string(what) + ", " + std::to_string(paid.minutes) + " min x " + dollars(hourly) + "/hr"; };
        text(Text::PaidBaseWords) = o.hourly ? worked("Base", o.hourly) : "Base pay";
        text(Text::PaidPeakWords) = o.hourly ? worked("Peak", o.hourlyPeak) : "Peak pay";
        text(Text::PaidBase) = dollars(paid.basePay);
        text(Text::PaidPeak) = dollars(paid.peakPay);
        text(Text::PaidTip) = dollars(paid.tip);
        text(Text::Stars) = plural(paid.stars, "star", "stars");
        text(Text::Review) = paid.review;
    }

    static int with(LastHundred rate, int value) { return rate.add(value), rate.percent(); }

    void rates() {
        const Record& r = driver_.record;
        char rating[16];
        std::snprintf(rating, sizeof(rating), "%.2f", r.rating());
        text(Text::Rating) = rating;
        text(Text::Acceptance) = percent(r.accepted.percent());
        text(Text::Completion) = percent(r.completed.percent());
        text(Text::OnTime) = percent(r.onTime.percent());
        text(Text::AcceptanceAfter) = percent(with(r.accepted, 0));
        text(Text::CompletionAfter) = percent(driver_.isRuined() ? r.completed.percent() : with(r.completed, 0));
        text(Text::DeclineWords) = driver_.isLastRefusal(world_)
                                       ? "This is your second decline within an hour. Hotbox takes you off Earn by Time and you go on by offer."
                                       : "Your acceptance rate counts your last 100 offers. The offer keeps running while you think.";
        text(Text::UnassignWords) = driver_.isRuined() ? "The food is ruined. Support cancels the order, pays you the base pay and leaves your completion rate alone." : "Your completion rate counts the last 100 orders you accepted. Hotbox drivers must stay at 90% or more.";
        text(Text::Tier) = tierName(r.tier());
        text(Text::TierHint) = r.atRisk()       ? "Your account is at risk. Shape up."
                                                : tierNeeds(r);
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
            text(at(Text::Day0Work, row * 3)) = plural(day.deliveries, "order", "orders") + ", " + duration(day.activeSeconds);
            text(at(Text::Day0Pay, row * 3)) = dollars(day.earned);
            view_.size(at(Size::Day0Bar, row)) = std::max(0.02f, static_cast<float>(day.earned) / static_cast<float>(most)) * kBarWidth;
        }
        const LateTip& tip = driver_.lastTip();
        text(Text::LastTip) = days.empty() ? "Your deliveries show up here, day by day."
                              : tip.cents  ? tip.from + " added " + dollars(tip.cents) + " to their tip after the delivery."
                                           : "Some customers add to their tip after the delivery.";
        text(Text::Reminder) = driver_.record.remindOfRush ? "Hotbox will tell you when lunch, dinner and their peak pay begin." : "";
    }
    // Slots of a list follow each other in the order the pages use them.
    template <typename Name>
    static Name at(Name first, size_t row) { return static_cast<Name>(static_cast<size_t>(first) + row); }

    static bool hasMap(Page page) {
        return page == Page::Home || page == Page::Looking || page == Page::Offer || page == Page::AddOn || page == Page::ToStore || page == Page::ToCustomer;
    }

    void map() {
        view_.on(Switch::Map) = around_.roads && hasMap(driver_.page());
        if (!view_.on(Switch::Map)) return;
        const Page page = driver_.page();
        const bool isOffer = page == Page::Offer || page == Page::AddOn, isTrip = page == Page::ToStore || page == Page::ToCustomer;
        const Road first = page == Page::ToCustomer ? Road{} : around_.roads->road(Leg::ToStore);
        Road second = isOffer || page == Page::ToCustomer ? around_.roads->road(Leg::ToDoor) : Road{};
        const Offer& order = isOffer ? driver_.asked() : driver_.offer();
        if (isOffer && !order.later.empty()) {
            const Road third = around_.roads->road(Leg::ToSecondDoor);
            second.insert(second.end(), third.begin(), third.end());
        }
        const std::vector<int> hot = isOffer || isTrip ? std::vector<int>{} : hotspots(world_.player, world_.hour);
        const Point driver = isOffer ? driver_.askedFrom() : world_.player;

        Bounds bounds;
        bounds.add(first), bounds.add(second);
        if (first.empty() && second.empty()) bounds.add(world_.player);
        constexpr Area kUnderPills{80, 220, 784, 440}, kOffer{80, 60, 784, 400}, kTrip{80, 60, 784, 360};
        const Projection on(bounds, isOffer ? kOffer : isTrip ? kTrip : kUnderPills);

        draw(on, first, Place::ToStore0, pages::kToStoreCount, isTrip || !hot.empty());
        draw(on, second, Place::ToDoor0, pages::kToDoorCount, isTrip);
        constexpr size_t kPerStreet = pages::kStreetCount / kStreets;
        for (size_t i = 0; i < kStreets; i++)
            draw(on, around_.roads->road(static_cast<Leg>(static_cast<size_t>(Leg::Street0) + i)), static_cast<Place>(static_cast<size_t>(Place::Street0) + i * kPerStreet), kPerStreet, false);
        for (size_t i = 0; i < hot.size(); i++) view_.place(Place::Hotspot0, i) = on.at(kMerchants[static_cast<size_t>(hot[i])].inside());
        if (isOffer || page == Page::ToStore) view_.place(Place::Store) = on.at(order.store);
        if (isOffer || page == Page::ToCustomer) view_.place(Place::Door) = on.at(order.door);
        if (isOffer && !order.later.empty()) view_.place(Place::SecondDoor) = on.at(order.later.front().door);
        view_.place(Place::Driver) = on.at(driver);
    }

    // A driven road is drawn only from where the driver is.
    void draw(const Projection& on, const Road& road, pages::Place first, size_t count, bool isDriven) {
        if (road.size() < 2) return;
        const Road points = evenly(road, count);
        for (size_t i = isDriven ? nearestOn(points, world_.player) : 0; i < points.size(); i++) view_.place(first, i) = on.at(points[i]);
    }

    void bars() {
        view_.size(Size::Countdown) = static_cast<float>(driver_.offerSecondsLeft(world_) / Driver::kOfferSeconds) * kBarWidth;
        view_.size(Size::Condition) = static_cast<float>(std::max(0.02, driver_.condition())) * kBarWidth;
        view_.on(Switch::Shaken) = driver_.condition() < 0.8;
    }

    bool isLeft() const { return !driver_.isHandedOver() && !driver_.isKept(); }
    static std::string handoffWords(const Drop& drop, bool isLeft) {
        const Spot spot = drop.note().spot;
        if (isLeft) return std::string("Leave it ") + spotWords(spot);
        return spot == Spot::FrontDoor ? "Hand it to the customer" : std::string("Meet them ") + spotWords(spot);
    }
    std::string storeTip() const {
        const Offer& o = driver_.offer();
        const std::string who = o.who().name, window = o.shop().hasWindow() ? " Or use the drive-thru: ask at the speaker." : "";
        return (o.askStaff ? "Ask the staff for " + who + "'s order." : "It waits on the counter, marked " + who) + window;
    }
    bool there(float reach) const {
        Point target;
        return driver_.target(target) && flatDistance(world_.player, target) <= reach;
    }

    std::vector<Button> buttons() const {
        constexpr bool kRed = true, kGrey = false;
        const Button reminder{driver_.record.remindOfRush ? "Stop rush hour reminders" : "Remind me at rush hour", Action::RemindOfRush, kGrey};
        const Button hotspot{"Directions to hotspot", Action::ToHotspot, kGrey};
        const Button help{"Help", Action::OpenHelp, kGrey}, message{"Message customer", Action::OpenMessages, kGrey}, back{"Back", Action::Back, kGrey};
        switch (driver_.page()) {
            case Page::Home: return {{"Go online", Action::GoOnline, kRed}, hotspot, {"Earnings", Action::OpenEarnings, kGrey}, {"Ratings", Action::OpenRatings, kGrey}};
            case Page::ChooseMode: return {{"Earn by Offer", Action::ByOffer, kRed}, {"Earn by Time", Action::ByTime, kGrey}};
            case Page::Looking: return {hotspot, {"Pause orders", Action::Pause, kGrey}, {"Earnings", Action::OpenEarnings, kGrey}, {"Go offline", Action::GoOffline, kGrey}};
            case Page::Paused: return {{"Resume", Action::Resume, kRed}, reminder, {"Go offline", Action::GoOffline, kGrey}};
            case Page::Offer: return {{"Accept  " + countdown(driver_.offerSecondsLeft(world_)), Action::Accept, kRed}, {"Decline", Action::Decline, kGrey, true}};
            case Page::ConfirmDecline: return {{"Decline offer", Action::ReallyDecline, kRed}, {"Keep offer", Action::KeepOffer, kGrey}};
            case Page::ToStore:
                if (there(Driver::kStoreReach)) return {{"Arrived at store", Action::ArrivedAtStore, kRed}, help};
                return {{"Directions", Action::Directions, kRed}, help};
            case Page::AtStore: {
                const Button waiting{"Say you're still waiting", Action::SayWaiting, kGrey};
                return {{"Confirm pickup", Action::ConfirmPickup, driver_.orderReady()}, driver_.orderReady() ? message : waiting, help};
            }
            case Page::ToCustomer:
                if (there(Driver::kDoorReach)) return {{"Arrived at customer", Action::ArrivedAtCustomer, kRed}, help};
                return {{"Directions", Action::Directions, kRed}, help};
            case Page::AtCustomer:
                if (isLeft() && !driver_.photoTaken()) return {{"Take photo", Action::TakePhoto, kRed}, message, help};
                if (driver_.isHandedOver() && !driver_.isCustomerHere()) return {{"Say you're here", Action::SayHere, kRed}, message, help};
                return {{"Complete delivery", Action::CompleteDelivery, kRed}, message, help};
            case Page::HelpPage:
                return {message, {driver_.pausesAfter() ? "Keep getting offers" : "Take a break after this order", Action::PauseAfter, kGrey},
                        {driver_.hasFood() ? "Cancel order" : "Unassign", Action::Unassign, kGrey}, back};
            case Page::Messages: {
                const Button first = driver_.stage() == Page::AtCustomer ? Button{"I'm here", Action::SayHere, kGrey}
                                     : driver_.stage() == Page::AtStore ? Button{"Still waiting for the kitchen", Action::SayWaiting, kGrey}
                                                                         : Button{"On my way", Action::SayOnMyWay, kGrey};
                return {first, {"Which entrance?", Action::AskWhichDoor, kGrey}, {"Call", Action::CallCustomer, kGrey}, back};
            }
            case Page::PinCode: {
                std::vector<Button> choices;
                constexpr Action kEnter[] = {Action::EnterPin0, Action::EnterPin1, Action::EnterPin2};
                for (size_t i = 0; i < std::size(kEnter); i++) choices.push_back({spaced(driver_.meeting().choices()[i]), kEnter[i], kGrey});
                choices.push_back({"Ask again", Action::AskPinAgain, kGrey});
                return choices;
            }
            case Page::AddOn: return {{"Add to route  " + countdown(driver_.offerSecondsLeft(world_)), Action::AddToRoute, kRed}, {"Decline", Action::SkipAddOn, kGrey, true}};
            case Page::ConfirmUnassign: return {{driver_.hasFood() ? "Cancel order" : "Unassign order", Action::ReallyUnassign, kRed}, {"Keep order", Action::KeepOrder, kGrey}};
            case Page::Paid:
                if (const Offer* next = driver_.next()) return {{std::string("Next: ") + next->shop().name, Action::KeepDriving, kRed}, {"Drop the next order", Action::DropNext, kGrey}};
                return {{driver_.pausesAfter() ? "Take a break" : "Keep driving", Action::KeepDriving, kRed}, {"Go offline", Action::GoOffline, kGrey}};
            case Page::Ended: return {{"Done", Action::CloseSummary, kRed}, reminder};
            case Page::Earnings: {
                const int64_t out = std::max<int64_t>(0, (driver_.record.balance - Driver::kFastPayFee) / 100);
                return {{out ? "Cash out " + wholeDollars(out) : "Nothing to cash out", Action::FastPay, out > 0}, {"Last days", Action::OpenHistory, kGrey}, {"Back", Action::Back, kGrey}};
            }
            case Page::History:
            case Page::Ratings: return {{"Back", Action::Back, kGrey}};
        }
        return {};
    }

    const Driver& driver_;
    const World& world_;
    const Surroundings& around_;
    View view_;
};

inline View paint(const Driver& driver, const World& world, const Surroundings& around) { return Painter(driver, world, around).paint(); }

}  // namespace hotbox
