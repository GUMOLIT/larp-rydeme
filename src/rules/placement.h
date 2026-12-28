// Where an order was left, seen from the customer's door.
#pragma once
#include <cmath>

#include "offer.h"

namespace hotbox {

enum class Placement { Good, InTheWay, TooFar };

inline constexpr float kLeftAtDoor = 8;  // metres: further away the order isn't delivered

// DOORWAY is the spot before the door, and FACING the way out. Every door is taken to open outward.
inline Placement placementOf(Point bag, Point doorway, float facing) {
    constexpr float kNear = 2.5f, kSwing = 0.8f, kHalfDoor = 0.55f;
    const float x = bag.x - doorway.x, y = bag.y - doorway.y;
    const float outward = y * std::cos(facing) - x * std::sin(facing), aside = std::fabs(x * std::cos(facing) + y * std::sin(facing));
    if (std::hypot(x, y) > kNear) return Placement::TooFar;
    return outward < kSwing && aside < kHalfDoor ? Placement::InTheWay : Placement::Good;
}

}  // namespace hotbox
