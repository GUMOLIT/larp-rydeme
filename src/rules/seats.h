// Which of a car's places are back seats. The numbers don't say: they differ from car to car, and places to hang on to
// outside are among them. Where one gets in does: a back door is as far out as the front one, and about a metre behind it.
#pragma once
#include <cmath>
#include <optional>
#include <vector>

#include "places.h"

namespace rydeme {

inline constexpr int kFrontSeat = 0;  // the driver's is -1

// Seen from the middle of the car: x to the right, y ahead. A place nobody knows the way to is 0, 0.
struct Place {
    int seat = 0;
    Point entry;
    bool isFree = true;
};

inline bool isBackDoor(Point front, Point entry) {
    const float behind = front.y - entry.y;
    return std::fabs(front.x) > 0.6f && std::fabs(std::fabs(entry.x) - std::fabs(front.x)) < 0.28f && behind > 0.55f && behind < 1.9f;
}

// The free back seat with the nearest door to who comes, else the one in front.
inline std::optional<int> seatFor(const std::vector<Place>& places, Point who, bool hasBackDoors) {
    std::optional<int> best;
    if (places.empty()) return best;
    float nearest = 0;
    for (const Place& place : places) {
        if (!hasBackDoors || place.seat == kFrontSeat || !place.isFree || !isBackDoor(places.front().entry, place.entry)) continue;
        const float away = flatDistance(who, place.entry);
        if (!best || away < nearest) best = place.seat, nearest = away;
    }
    if (!best && places.front().isFree) best = kFrontSeat;
    return best;
}

// Whoever sits inside is between the doors and not on the hood.
inline bool isInside(Point front, Point sits) { return std::fabs(sits.x) < std::fabs(front.x) && sits.y < front.y + 0.7f && sits.y > front.y - 2.2f; }

}  // namespace rydeme
