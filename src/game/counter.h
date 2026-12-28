// Room for a bag on a restaurant's counter, between the tills, trays and cups the game puts there.
#pragma once
#include <cmath>
#include <optional>

#include "sdk/inc/main.h"
#include "../rules/places.h"

namespace counter {

inline constexpr float kFeetToHeart = 1;

inline std::optional<float> topAt(hotbox::Point place, Entity except) {
    const float feet = place.z - kFeetToHeart;
    const Vector3 from{place.x, place.y, feet + 1.5f}, to{place.x, place.y, feet + 0.7f};
    VhRayHit hit = {};
    if (raycast(&from, &to, VH_RAY_ALL, except, 0, &hit) <= 0) return std::nullopt;
    return hit.pos.z;
}

inline std::optional<float> flatTopAt(const hotbox::Station& station, float ahead, float aside, Entity except) {
    constexpr float kHalfBag = 0.13f, kFlat = 0.015f;
    const auto middle = topAt(station.ahead(ahead, aside), except);
    if (!middle) return std::nullopt;
    for (const float x : {-kHalfBag, kHalfBag})
        for (const float y : {-kHalfBag, kHalfBag}) {
            const auto corner = topAt(station.ahead(ahead + y, aside + x), except);
            if (!corner || std::fabs(*corner - *middle) > kFlat) return std::nullopt;
        }
    return middle;
}

// Empty while the room is not loaded, or when the counter is full. The lowest flat place is the counter itself, not a till.
inline std::optional<Vector3> freePlace(const hotbox::Station& station, Entity except) {
    constexpr float kLower = 0.03f;
    std::optional<Vector3> best;
    for (const float aside : {0.f, 0.3f, -0.3f, 0.5f, -0.5f, 0.7f, -0.7f, 0.9f, -0.9f, 1.1f, -1.1f})
        for (const float ahead : {0.95f, 0.8f}) {
            const auto top = flatTopAt(station, ahead, aside, except);
            if (!top || (best && *top > best->z - kLower)) continue;
            const hotbox::Point at = station.ahead(ahead, aside);
            best = Vector3{at.x, at.y, *top};
        }
    return best;
}

}  // namespace counter
