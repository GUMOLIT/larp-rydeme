// A request: who wants to go where, and what it pays.
#pragma once
#include <algorithm>
#include <cmath>
#include <iterator>
#include <optional>
#include <vector>

#include "catalog.h"
#include "record.h"
#include "steps.h"

namespace rydeme {

enum class Product { Standard, Premium };
enum class Demand { Quiet, Busy, VeryBusy };

// People go to work, come home, and go out.
inline Demand demandAt(int hour) {
    if ((hour >= 7 && hour < 10) || (hour >= 16 && hour < 19) || hour >= 22 || hour < 3) return Demand::VeryBusy;
    if (hour >= 10) return Demand::Busy;
    return Demand::Quiet;
}
inline double averageWaitSeconds(Demand demand) { return demand == Demand::VeryBusy ? 12 : demand == Demand::Busy ? 22 : 40; }

inline constexpr float kBusyReach = 220;  // who waits this near to a busy area waits half as long
inline constexpr size_t kBusyShown = 4;

inline Crowd crowdAt(int hour) { return hour >= 6 && hour < 16 ? Crowd::Lunch : hour >= 16 && hour < 22 ? Crowd::Dinner : Crowd::Night; }

// The nearest ones, nearest first.
inline std::vector<int> busyAreas(Point player, int hour) {
    std::vector<int> busy;
    for (int i = 0; i < kVenueCount; i++)
        if (kVenues[i].crowd == crowdAt(hour)) busy.push_back(i);
    std::sort(busy.begin(), busy.end(), [&](int a, int b) { return flatDistance(player, kVenues[a].at) < flatDistance(player, kVenues[b].at); });
    if (busy.size() > kBusyShown) busy.resize(kBusyShown);
    return busy;
}
inline bool isAtBusyArea(Point player, int hour) {
    const std::vector<int> busy = busyAreas(player, hour);
    return !busy.empty() && flatDistance(player, kVenues[busy.front()].at) < kBusyReach;
}

// In percent of the fare that comes on top.
inline int surgeAt(Point player, int hour) {
    const Demand demand = demandAt(hour);
    return (demand == Demand::VeryBusy ? 30 : demand == Demand::Busy ? 10 : 0) + (isAtBusyArea(player, hour) ? 20 : 0);
}

struct Ride {
    int person = 0;
    Product product = Product::Standard;
    Stop pickup, dropoff;
    float milesAway = 0, miles = 0;  // to the pickup, and of the trip
    int surge = 0;                   // percent
    int fare = 0, surgePay = 0, tip = 0;  // cents; the tip is a secret until the end
    int minutes = 0;                 // the app's estimate for the trip
    double pickupSeconds = 0, tripSeconds = 0;  // until the passenger calls it late
    bool comes = true;               // FALSE: nobody will be at the pickup
    bool isPriority = false;

    const Person& who() const { return kPeople[person]; }
    int pay() const { return fare + surgePay; }
};

// How often something out of the ordinary happens.
struct Chances {
    double noShow = 0.07, lateTip = 0.1, firstText = 0.45, pickyStar = 0.08;
};
inline constexpr Chances kNothingUnusual{0, 0, 0, 0};

inline constexpr int kBaseFare = 275, kPerMile = 260, kLeastFare = 550;
inline int fareFor(float miles, Product product) {
    const int plain = std::max(kLeastFare, kBaseFare + static_cast<int>(std::lround(miles * kPerMile)));
    return product == Product::Premium ? plain * 17 / 10 : plain;
}

// The app's own numbers for a way of this length.
inline void setMiles(Ride& ride, float away, float trip) {
    ride.milesAway = away, ride.miles = trip;
    ride.fare = fareFor(trip, ride.product);
    ride.surgePay = ride.fare * ride.surge / 100;
    ride.minutes = 3 + static_cast<int>(std::lround(trip * 4));
    ride.pickupSeconds = 60 + away * 110;
    ride.tripSeconds = 60 + trip * 110;
}

// People with good manners tip more often, and Premium riders tip more.
inline int rollTip(Random& random, const Person& who, Product product) {
    if (!random.chance(std::clamp((who.rating - 400) / 130.0, 0.1, 0.75))) return 0;
    const int tip = random.chance(0.06) ? random.between(1000, 2400) : random.between(4, 24) * 25;
    return product == Product::Premium ? tip * 3 / 2 : tip;
}

// Where the last rides began and ended, so that nobody orders there again for a while.
class Recent {
public:
    void add(Point place) {
        places_.push_back(place);
        if (places_.size() > kKept) places_.erase(places_.begin());
    }
    bool has(Point place) const {
        return std::any_of(places_.begin(), places_.end(), [&](Point p) { return flatDistance(p, place) < kSameCorner; });
    }

private:
    static constexpr size_t kKept = 60;  // of 30 rides
    static constexpr float kSameCorner = 120;
    std::vector<Point> places_;
};

struct Market {
    Point player;
    int hour = 12;
    Product product = Product::Standard;
    Tier tier = Tier::Plain;
    Chances chances = kNothingUnusual;
    Recent recent = {};
};

struct Range {
    float nearest, farthest;
    bool holds(Point from, Point place) const {
        const float away = flatDistance(from, place);
        return away > nearest && away < farthest;
    }
};
inline constexpr Range kPickups{60, 1600}, kTrips{500, 6000};

inline bool isAnyoneNear(Point player) {
    const auto isNear = [&](const Spot& s) { return kPickups.holds(player, s.at); };
    return std::any_of(std::begin(kPavements), std::end(kPavements), isNear) || std::any_of(std::begin(kAddresses), std::end(kAddresses), isNear);
}

// Picks one end of a ride. A place near the last rides comes only when there is no other.
struct Search {
    Random& random;
    const Recent& recent;
    Point from;
    Range range;

    template <class Places, class Make> std::optional<Stop> among(const Places& places, Make make) const {
        std::vector<Stop> fresh, known;
        for (const auto& place : places)
            if (range.holds(from, place.at)) (recent.has(place.at) ? known : fresh).push_back(make(place));
        const std::vector<Stop>& all = fresh.empty() ? known : fresh;
        if (all.empty()) return std::nullopt;
        // Most rides are short: the nearer of two picks.
        const Stop &a = any(all), &b = any(all);
        return flatDistance(from, a.at) < flatDistance(from, b.at) ? a : b;
    }

    const Stop& any(const std::vector<Stop>& all) const { return all[static_cast<size_t>(random.below(static_cast<int>(all.size())))]; }
};

inline constexpr double kPickupsAtDoors = 0.45, kDropoffsAtVenues = 0.15, kDropoffsAtDoors = 0.35;  // the others are along the streets

inline std::optional<Stop> pickPickup(Random& random, const Market& market) {
    const Search search{random, market.recent, market.player, kPickups};
    std::optional<Stop> stop;
    if (random.chance(kPickupsAtDoors)) stop = search.among(kAddresses, doorStop);
    if (!stop) stop = search.among(kPavements, pavementStop);
    return stop ? stop : search.among(kAddresses, doorStop);
}

inline std::optional<Stop> pickDropoff(Random& random, const Market& market, Point pickup) {
    const Search search{random, market.recent, pickup, kTrips};
    const double kind = random.unit();
    std::optional<Stop> stop;
    if (kind < kDropoffsAtVenues) stop = search.among(kVenues, venueStop);
    else if (kind < kDropoffsAtVenues + kDropoffsAtDoors) stop = search.among(kAddresses, doorStop);
    return stop ? stop : search.among(kPavements, pavementStop);
}

// FALSE when nobody is near enough.
inline bool makeRide(Random& random, const Market& market, Ride& out) {
    const std::optional<Stop> pickup = pickPickup(random, market);
    if (!pickup) return false;
    const std::optional<Stop> dropoff = pickDropoff(random, market, pickup->at);
    if (!dropoff) return false;
    Ride ride;
    ride.product = market.product, ride.pickup = *pickup, ride.dropoff = *dropoff;
    ride.person = random.below(kPersonCount);
    ride.surge = surgeAt(market.player, market.hour);
    ride.comes = !random.chance(market.chances.noShow);
    ride.tip = rollTip(random, ride.who(), ride.product);
    setMiles(ride, streetMiles(market.player, ride.pickup.at), streetMiles(ride.pickup.at, ride.dropoff.at));
    out = ride;
    return true;
}

// A driver of a high level sometimes gets the better of two.
inline bool makeBestRide(Random& random, const Market& market, Ride& out) {
    if (!makeRide(random, market, out)) return false;
    Ride other;
    if (!random.chance(priorityOf(market.tier)) || !makeRide(random, market, other)) return true;
    const auto worth = [](const Ride& r) { return static_cast<float>(r.pay()) / (r.milesAway + r.miles + 0.5f); };
    if (worth(other) > worth(out)) out = other;
    out.isPriority = true;
    return true;
}

}  // namespace rydeme
