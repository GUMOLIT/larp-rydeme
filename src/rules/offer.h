#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "catalog.h"
#include "random.h"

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
    std::vector<int> dishes;
    float miles = 0;           // from the driver by the store to the customer
    int basePay = 0, peakPay = 0, tip = 0;  // cents
    int minutes = 0;           // the app's estimate
    double secondsAllowed = 0; // until the customer calls it late

    const Merchant& shop() const { return kMerchants[merchant]; }
    const Customer& who() const { return kCustomers[customer]; }
    const Instruction& note() const { return kInstructions[instruction]; }
    bool onCorner() const { return note().handoff == Handoff::MeetOutside; }
    int total() const { return basePay + peakPay + tip; }
    // The app hides part of a big tip and says the total may be higher.
    static constexpr int kShownTip = 600;
    int guaranteed() const { return basePay + peakPay + std::min(tip, kShownTip); }
    bool mayBeHigher() const { return tip > kShownTip; }
};

inline constexpr float kReachMetres = 3500;     // how far the app looks for a store
inline constexpr float kNearestDoor = 250, kFarthestDoor = 3000;

inline int distancePay(float miles) { return 225 + static_cast<int>(std::lround(miles * 95)); }

inline int rollTip(Random& random) {
    if (random.chance(0.12)) return 0;
    if (random.chance(0.06)) return random.between(1200, 2600);
    return random.between(4, 34) * 25;
}

inline constexpr int kHourlyCents = 1450;
inline int timePay(int minutes) { return kHourlyCents * minutes / 60; }

inline std::vector<int> storesNear(Point player) {
    std::vector<int> stores;
    for (int i = 0; i < kMerchantCount; i++)
        if (flatDistance(player, kMerchants[i].at) < kReachMetres) stores.push_back(i);
    return stores;
}

inline bool isWithinDelivery(Point store, Point to) {
    const float away = flatDistance(store, to);
    return away > kNearestDoor && away < kFarthestDoor;
}
inline std::vector<Address> doorsNear(Point store) {
    std::vector<Address> doors;
    for (const Address& door : kAddresses)
        if (isWithinDelivery(store, door.at)) doors.push_back(door);
    return doors;
}
inline std::vector<Address> cornersNear(Point store) {
    std::vector<Address> corners;
    for (const Point& corner : kCorners)
        if (isWithinDelivery(store, corner)) corners.push_back({corner, 0});
    return corners;
}

inline int pickInstruction(Random& random, bool corners, bool doors) {
    for (;;) {
        const int pick = random.below(kInstructionCount);
        if (kInstructions[pick].handoff == Handoff::MeetOutside ? corners : doors) return pick;
    }
}

// FALSE when no restaurant is near enough: the zone has no offers.
inline bool makeOffer(Random& random, Point player, int hour, Mode mode, Offer& out) {
    const std::vector<int> stores = storesNear(player);
    if (stores.empty()) return false;
    Offer offer;
    offer.merchant = stores[random.below(static_cast<int>(stores.size()))];
    offer.store = offer.shop().at;
    const std::vector<Address> doors = doorsNear(offer.store), corners = cornersNear(offer.store);
    if (doors.empty() && corners.empty()) return false;
    offer.instruction = pickInstruction(random, !corners.empty(), !doors.empty());
    const std::vector<Address>& places = offer.onCorner() ? corners : doors;
    // Most orders come from close by: the nearer of two picks.
    const Address first = places[random.below(static_cast<int>(places.size()))];
    const Address second = places[random.below(static_cast<int>(places.size()))];
    const Address& place = flatDistance(offer.store, first.at) < flatDistance(offer.store, second.at) ? first : second;
    offer.door = place.at, offer.facing = place.facing;
    offer.houseNumber = houseNumber(offer.door);
    offer.customer = random.below(kCustomerCount);
    for (int left = random.between(1, 4), dish = random.below(kDishesPerMenu); left > 0; left--, dish = (dish + 1) % kDishesPerMenu)
        offer.dishes.push_back(dish);
    offer.miles = streetMiles(player, offer.store) + streetMiles(offer.store, offer.door);
    offer.minutes = 8 + static_cast<int>(std::lround(offer.miles * 4));
    offer.basePay = mode == Mode::ByTime ? timePay(offer.minutes) : distancePay(offer.miles);
    offer.peakPay = mode == Mode::ByTime ? 0 : peakPayCents(hour);
    offer.tip = rollTip(random);
    offer.secondsAllowed = 90 + offer.miles * 110;
    out = offer;
    return true;
}

}  // namespace hotbox
