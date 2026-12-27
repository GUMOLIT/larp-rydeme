// The name of the street at a place, as the game's own map gives it. Empty on a game build whose code is not as expected.
#pragma once
#include <cmath>
#include <cstring>
#include <string>

#include "sdk/inc/natives.h"
#include "../rules/places.h"

namespace street {

// The road network knows a road by an id. The game's table of roads, read by this function, has the label of its name.
struct Road {
    uint32_t label;
};
using FindRoad = const Road* (*)(uint32_t id);
inline constexpr uintptr_t kFindRoad = 0x2b06d20;
inline constexpr uint8_t kFindRoadStarts[] = {0x56, 0x57, 0x53, 0x85, 0xC9, 0x0F, 0x84, 0x91, 0x00, 0x00, 0x00, 0x8B, 0x05};

inline FindRoad findRoad() {
    static const FindRoad found = [] {
        size_t size = 0;
        const auto* image = static_cast<const uint8_t*>(getGameImage(&size));
        const bool asExpected = image && size > kFindRoad + sizeof(kFindRoadStarts) && !std::memcmp(image + kFindRoad, kFindRoadStarts, sizeof(kFindRoadStarts));
        return asExpected ? reinterpret_cast<FindRoad>(reinterpret_cast<uintptr_t>(image) + kFindRoad) : nullptr;
    }();
    return found;
}

inline std::string nameAt(Vector3 at) {
    Hash road = 0, crossing = 0;
    PATHFIND::GET_STREET_NAME_AT_COORD(at, reinterpret_cast<Any>(&road), reinterpret_cast<Any>(&crossing));
    const Road* known = road && findRoad() ? findRoad()(road) : nullptr;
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

}  // namespace street
