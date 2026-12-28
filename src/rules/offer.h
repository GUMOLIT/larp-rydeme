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

struct Offer {
    int merchant = 0, customer = 0, instruction = 0;
    Point store, door;
    float facing = 0;          // the way the customer looks when they stand at the door
    int houseNumber = 0;
    bool askStaff = false;     // the staff keep the bag until the driver asks, otherwise it waits on the counter
    std::vector<int> dishes;
    float miles = 0;           // from the driver by the store to the customer
    int basePay = 0, peakPay = 0, tip = 0;  // cents
    int hourly = 0, hourlyPeak = 0;         // cents, for who earns by time
    bool isPriority = false;                // the better of two, for a driver of a high level
    int minutes = 0;           // the app's estimate
    double secondsAllowed = 0; // until the customer calls it late

    const Merchant& shop() const { return kMerchants[merchant]; }
    const Customer& who() const { return kCustomers[customer]; }
    const Instruction& note() const { return kInstructions[instruction]; }
    bool onCorner() const { return note().spot == Spot::Corner; }
    int total() const { return basePay + peakPay + tip; }
    // The app hides part of a big tip and says the total may be higher.
    static constexpr int kShownTip = 600;
    int guaranteed() const { return basePay + peakPay + std::min(tip, kShownTip); }
    bool mayBeHigher() const { return tip > kShownTip; }
};

inline constexpr float kReachMetres = 3500;     // how far the app looks for a store
inline constexpr float kNearestDoor = 250, kFarthestDoor = 3000;

inline constexpr double kStaffKeepIt = 0.5;

// How often something out of the ordinary happens.
struct Chances {
    double lateTip = 0.12;
};
inline constexpr Chances kNothingUnusual{0};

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

// FALSE when no restaurant is near enough: the zone has no offers.
inline bool makeOffer(Random& random, Point player, int hour, Mode mode, Offer& out) {
    const std::vector<int> stores = storesNear(player);
    if (stores.empty()) return false;
    Offer offer;
    offer.merchant = stores[random.below(static_cast<int>(stores.size()))];
    offer.store = offer.shop().inside();
    if (std::all_of(std::begin(kSpots), std::end(kSpots), [&](Spot spot) { return placesNear(offer.store, spot).empty(); })) return false;
    std::vector<Address> places;
    while (places.empty()) {
        offer.instruction = random.below(kInstructionCount);
        places = placesNear(offer.store, offer.note().spot);
    }
    // Most orders come from close by: the nearer of two picks.
    const Address first = places[random.below(static_cast<int>(places.size()))];
    const Address second = places[random.below(static_cast<int>(places.size()))];
    const Address& place = flatDistance(offer.store, first.at) < flatDistance(offer.store, second.at) ? first : second;
    offer.door = place.at, offer.facing = place.facing;
    offer.houseNumber = houseNumber(offer.door);
    offer.customer = random.below(kCustomerCount);
    offer.askStaff = random.chance(kStaffKeepIt);
    for (int left = random.between(1, 4), dish = random.below(kDishesPerMenu); left > 0; left--, dish = (dish + 1) % kDishesPerMenu)
        offer.dishes.push_back(dish);
    offer.miles = streetMiles(player, offer.store) + streetMiles(offer.store, offer.door);
    offer.minutes = 8 + static_cast<int>(std::lround(offer.miles * 4));
    if (mode == Mode::ByTime) offer.hourly = kHourlyCents, offer.hourlyPeak = peakPayCents(hour);
    offer.basePay = mode == Mode::ByTime ? timePay(offer.hourly, offer.minutes) : distancePay(offer.miles);
    offer.peakPay = mode == Mode::ByTime ? timePay(offer.hourlyPeak, offer.minutes) : peakPayCents(hour);
    offer.tip = rollTip(random);
    offer.secondsAllowed = 90 + offer.miles * 110;
    out = offer;
    return true;
}

// A driver of a high level sometimes gets the better of two offers.
inline bool makeOfferFor(Tier tier, Random& random, Point player, int hour, Mode mode, Offer& out) {
    if (!makeOffer(random, player, hour, mode, out)) return false;
    Offer other;
    if (!random.chance(priorityOf(tier)) || !makeOffer(random, player, hour, mode, other)) return true;
    const auto worth = [](const Offer& offer) { return static_cast<float>(offer.total()) / (offer.miles + 1); };
    if (worth(other) > worth(out)) out = other;
    out.isPriority = true;
    return true;
}

}  // namespace hotbox
