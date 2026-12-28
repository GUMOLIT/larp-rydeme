#pragma once
#include <algorithm>
#include <cmath>
#include <iterator>
#include <string>
#include <vector>

#include "catalog.h"
#include "random.h"
#include "record.h"

namespace hotbox {

enum class Mode { ByOffer, ByTime };
enum class Demand { Quiet, Busy, VeryBusy };

// Breakfast, lunch, dinner and the late crowd, as on the zone map.
inline Demand demandAt(int hour) {
    if ((hour >= 11 && hour < 14) || (hour >= 17 && hour < 21)) return Demand::VeryBusy;
    if ((hour >= 7 && hour < 11) || (hour >= 21 || hour < 2)) return Demand::Busy;
    return Demand::Quiet;
}
inline int peakPayCents(int hour) {
    switch (demandAt(hour)) {
        case Demand::VeryBusy: return 250;
        case Demand::Busy: return 100;
        default: return 0;
    }
}
inline double averageWaitSeconds(Demand demand) {
    return demand == Demand::VeryBusy ? 14 : demand == Demand::Busy ? 26 : 45;
}

// What people order at an hour. A restaurant that serves it is a hotspot.
inline bool isPopularAt(Food food, int hour) {
    if (hour >= 6 && hour < 11) return food == Food::Waffles || food == Food::Chicken;
    if (hour >= 11 && hour < 16) return food == Food::Burgers || food == Food::Tacos || food == Food::Latin;
    if (hour >= 16 && hour < 21) return food == Food::Barbecue || food == Food::Seafood || food == Food::Chicken;
    return food == Food::Tacos || food == Food::Burgers || food == Food::Waffles;
}

inline constexpr float kHotspotReach = 200;  // who waits this near to one waits half as long
inline constexpr size_t kHotspotsShown = 4;

// The nearest ones, nearest first.
inline std::vector<int> hotspots(Point player, int hour) {
    std::vector<int> hot;
    for (int i = 0; i < kMerchantCount; i++)
        if (isPopularAt(kMerchants[i].food, hour)) hot.push_back(i);
    const auto away = [&](int store) { return flatDistance(player, kMerchants[store].inside()); };
    std::sort(hot.begin(), hot.end(), [&](int a, int b) { return away(a) < away(b); });
    if (hot.size() > kHotspotsShown) hot.resize(kHotspotsShown);
    return hot;
}
inline bool isAtHotspot(Point player, int hour) {
    const std::vector<int> hot = hotspots(player, hour);
    return !hot.empty() && flatDistance(player, kMerchants[hot.front()].inside()) < kHotspotReach;
}

// Whether who wants the order handed to them is waiting for it. Away: they don't come and don't answer.
enum class Presence { AtTheDoor, Inside, Away };

// One customer's part of an order.
struct Drop {
    int customer = 0, instruction = 0;
    Point door;
    float facing = 0;          // the way the customer looks when they stand at the door
    int houseNumber = 0;
    std::vector<int> dishes;
    int tip = 0;               // cents
    int pin = 0;               // four digits that the customer says at the handover, 0 for none
    Presence presence = Presence::AtTheDoor;

    const Customer& who() const { return kCustomers[customer]; }
    const Instruction& note() const { return kInstructions[instruction]; }
    bool onCorner() const { return note().spot == Spot::Corner; }
};

// The order starts with the customer whose turn it is.
struct Offer : Drop {
    int merchant = 0;
    Point store;
    std::vector<Drop> later;   // from the same kitchen and in the same direction
    bool askStaff = false;     // the staff keep the bag until the driver asks, otherwise it waits on the counter
    float miles = 0;           // from the driver by the store to the customer
    int basePay = 0, peakPay = 0;  // cents
    int hourly = 0, hourlyPeak = 0;         // cents, for who earns by time
    bool isPriority = false;                // the better of two, for a driver of a high level
    int minutes = 0;           // the app's estimate
    double secondsAllowed = 0; // until the customer calls it late

    const Merchant& shop() const { return kMerchants[merchant]; }
    int tips() const {
        int sum = tip;
        for (const Drop& drop : later) sum += drop.tip;
        return sum;
    }
    int drops() const { return 1 + static_cast<int>(later.size()); }
    int total() const { return basePay + peakPay + tips(); }
    bool nextDrop() {
        if (later.empty()) return false;
        static_cast<Drop&>(*this) = later.front();
        later.erase(later.begin());
        return true;
    }
    // The app hides part of a big tip and says the total may be higher.
    static constexpr int kShownTip = 600;
    int guaranteed() const { return basePay + peakPay + std::min(tips(), kShownTip); }
    bool mayBeHigher() const { return tips() > kShownTip; }
};

inline constexpr float kReachMetres = 3500;     // how far the app looks for a store
inline constexpr float kNearestDoor = 250, kFarthestDoor = 3000;

inline constexpr double kStaffKeepIt = 0.5;

// How often something out of the ordinary happens.
struct Chances {
    double lateTip = 0.12;
    double twoStops = 0.15;   // the kitchen has a second order for the same direction
    double addOn = 0.35;      // another order comes while the driver is on the way to a customer
    double pin = 0.2, inside = 0.15, away = 0.1;  // of the orders that are handed over
    double firstText = 0.5;   // the customer writes before the food is picked up
};
inline constexpr Chances kNothingUnusual{0, 0, 0, 0, 0, 0, 0};

inline int distancePay(float miles) { return 225 + static_cast<int>(std::lround(miles * 95)); }

inline int rollTip(Random& random) {
    if (random.chance(0.12)) return 0;
    if (random.chance(0.06)) return random.between(1200, 2600);
    return random.between(4, 34) * 25;
}

inline constexpr int kHourlyCents = 1450;
inline int timePay(int hourly, int minutes) { return hourly * minutes / 60; }

inline std::vector<int> storesNear(Point player) {
    std::vector<int> stores;
    for (int i = 0; i < kMerchantCount; i++)
        if (flatDistance(player, kMerchants[i].inside()) < kReachMetres) stores.push_back(i);
    return stores;
}

inline bool isWithinDelivery(Point store, Point to) {
    const float away = flatDistance(store, to);
    return away > kNearestDoor && away < kFarthestDoor;
}
inline std::vector<Address> placesNear(Point store, Spot spot) {
    std::vector<Address> places;
    const auto add = [&](const Address& place) {
        if (isWithinDelivery(store, place.at)) places.push_back(place);
    };
    switch (spot) {
        case Spot::FrontDoor: std::for_each(std::begin(kAddresses), std::end(kAddresses), add); break;
        case Spot::BackDoor: std::for_each(std::begin(kBackDoors), std::end(kBackDoors), add); break;
        case Spot::Corner:
            for (const Point& corner : kCorners) add({corner, 0});
    }
    return places;
}

inline constexpr float kNearestNext = 60, kFarthestNext = 1200;  // from one door of an order to its next

// The customer and what they want, without the way there.
inline Drop makeDrop(Random& random, const Address& place, int instruction, const Chances& chances) {
    Drop drop;
    drop.instruction = instruction;
    drop.door = place.at, drop.facing = place.facing;
    drop.houseNumber = houseNumber(drop.door);
    drop.customer = random.below(kCustomerCount);
    for (int left = random.between(1, 4), dish = random.below(kDishesPerMenu); left > 0; left--, dish = (dish + 1) % kDishesPerMenu)
        drop.dishes.push_back(dish);
    drop.tip = rollTip(random);
    if (!drop.note().inPerson) return drop;
    if (random.chance(chances.away)) drop.presence = Presence::Away;
    else if (random.chance(chances.inside)) drop.presence = Presence::Inside;
    if (random.chance(chances.pin)) drop.pin = random.between(1000, 9999);
    return drop;
}

inline void addSecondStop(Random& random, const Chances& chances, Offer& offer) {
    const int instruction = random.below(kInstructionCount);
    std::vector<Address> places = placesNear(offer.store, kInstructions[instruction].spot);
    std::erase_if(places, [&](const Address& place) {
        const float away = flatDistance(place.at, offer.door);
        return away < kNearestNext || away > kFarthestNext;
    });
    if (places.empty()) return;
    offer.later.push_back(makeDrop(random, places[random.below(static_cast<int>(places.size()))], instruction, chances));
    if (offer.later.front().customer == offer.customer) offer.later.front().customer = (offer.customer + 1) % kCustomerCount;
}

// Pay and time follow from the way.
inline void setMiles(Offer& offer, float miles) {
    offer.miles = miles;
    offer.minutes = 8 * offer.drops() + static_cast<int>(std::lround(miles * 4));
    offer.basePay = offer.hourly ? timePay(offer.hourly, offer.minutes) : distancePay(miles);
    if (offer.hourly) offer.peakPay = timePay(offer.hourlyPeak, offer.minutes);
    offer.secondsAllowed = 90 + miles * 110;
}

inline float estimatedMiles(Point player, const Offer& offer) {
    float miles = streetMiles(player, offer.store) + streetMiles(offer.store, offer.door);
    Point from = offer.door;
    for (const Drop& drop : offer.later) miles += streetMiles(from, drop.door), from = drop.door;
    return miles;
}

struct Market {
    Point player;
    int hour = 12;
    Mode mode = Mode::ByOffer;
    Tier tier = Tier::Plain;
    Chances chances = kNothingUnusual;
};

// FALSE when no restaurant is near enough: the zone has no offers.
inline bool makeOffer(Random& random, const Market& market, Offer& out) {
    const std::vector<int> stores = storesNear(market.player);
    if (stores.empty()) return false;
    Offer offer;
    offer.merchant = stores[random.below(static_cast<int>(stores.size()))];
    offer.store = offer.shop().inside();
    if (std::all_of(std::begin(kSpots), std::end(kSpots), [&](Spot spot) { return placesNear(offer.store, spot).empty(); })) return false;
    std::vector<Address> places;
    int instruction = 0;
    while (places.empty()) {
        instruction = random.below(kInstructionCount);
        places = placesNear(offer.store, kInstructions[instruction].spot);
    }
    // Most orders come from close by: the nearer of two picks.
    const Address first = places[random.below(static_cast<int>(places.size()))];
    const Address second = places[random.below(static_cast<int>(places.size()))];
    const Address& place = flatDistance(offer.store, first.at) < flatDistance(offer.store, second.at) ? first : second;
    static_cast<Drop&>(offer) = makeDrop(random, place, instruction, market.chances);
    if (random.chance(market.chances.twoStops)) addSecondStop(random, market.chances, offer);
    offer.askStaff = random.chance(kStaffKeepIt);
    if (market.mode == Mode::ByTime) offer.hourly = kHourlyCents, offer.hourlyPeak = peakPayCents(market.hour);
    else offer.peakPay = peakPayCents(market.hour) * offer.drops();
    setMiles(offer, estimatedMiles(market.player, offer));
    out = offer;
    return true;
}

// A driver of a high level sometimes gets the better of two offers.
inline bool makeBestOffer(Random& random, const Market& market, Offer& out) {
    if (!makeOffer(random, market, out)) return false;
    Offer other;
    if (!random.chance(priorityOf(market.tier)) || !makeOffer(random, market, other)) return true;
    const auto worth = [](const Offer& offer) { return static_cast<float>(offer.total()) / (offer.miles + 1); };
    if (worth(other) > worth(out)) out = other;
    out.isPriority = true;
    return true;
}

}  // namespace hotbox
