// The name of the street at a place, as the game's own map gives it. Empty on a game build whose code is not as expected.
#pragma once
#include <cmath>
#include <string>

#include "sdk/inc/natives.h"
#include "../rules/places.h"
#include "image.h"

namespace street {

// The road network knows a road by an id. The game's table of roads, read by this function, has the label of its name.
struct Road {
    uint32_t label;
};
inline constexpr image::Place kFindRoad{0x2b06d20, {0x56, 0x57, 0x53, 0x85, 0xC9, 0x0F, 0x84, 0x91}};

inline const Road* find(uint32_t id) {
    static const bool known = image::holds(kFindRoad);
    return id && known ? image::call<const Road* (*)(uint32_t)>(kFindRoad, id) : nullptr;
}

inline std::string nameAt(Vector3 at) {
    Hash road = 0, crossing = 0;
    PATHFIND::GET_STREET_NAME_AT_COORD(at, reinterpret_cast<Any>(&road), reinterpret_cast<Any>(&crossing));
    const Road* known = find(road);
    char name[96] = {};
    return known && textLabelGet(known->label, name, sizeof(name)) > 0 ? name : "";
}

// A door or a counter is beside its street, so the look goes outwards until it meets one.
inline std::string nameNear(hotbox::Point p) {
    for (const float reach : {0.f, 15.f, 30.f, 50.f, 80.f, 120.f}) {
        for (int turn = 0; turn < (reach > 0 ? 8 : 1); turn++) {
            const float angle = static_cast<float>(turn) * 0.785398f;
            const std::string name = nameAt({p.x + reach * std::cos(angle), p.y + reach * std::sin(angle), p.z});
            if (!name.empty()) return name;
        }
    }
    return "";
}

// Both streets of a crossing, or the one that is known.
inline std::string cornerNear(hotbox::Point p) {
    const std::string first = nameNear(p);
    for (const float reach : {15.f, 30.f, 45.f}) {
        for (int turn = 0; turn < 8; turn++) {
            const float angle = static_cast<float>(turn) * 0.785398f;
            const std::string name = nameAt({p.x + reach * std::cos(angle), p.y + reach * std::sin(angle), p.z});
            if (!name.empty() && name != first) return first + " & " + name;
        }
    }
    return first;
}

}  // namespace street
