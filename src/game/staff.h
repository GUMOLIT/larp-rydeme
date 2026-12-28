// The person of the staff at a counter or a window: takes the name of an order, and holds the bag out.
#pragma once
#include <algorithm>

#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"
#include "../rules/places.h"
#include "speech.h"

class Staff {
public:
    // Looks for whoever stands there now, as shifts change. FALSE when nobody does.
    bool find(const hotbox::Station& station, Ped player) {
        if (isAt(person_, station)) return true;
        person_ = {};
        const Vector3 place{station.staff.x, station.staff.y, station.staff.z};
        Entity around[16];
        const int found = std::min(worldGetNear(VH_WORLD_PEDS, &place, kNear, around, 16), 16);
        for (int i = 0; i < found && !person_.valid(); i++)
            if (around[i] != player && PED::IS_PED_HUMAN(around[i]) && isAt(around[i], station)) person_ = around[i];
        return person_.valid();
    }

    Ped ped() const { return person_; }
    void say(Ped to, uint32_t occasion) const { speech::say(person_, to, occasion); }

private:
    static constexpr float kNear = 2.2f;

    static bool isAt(Ped who, const hotbox::Station& station) {
        if (!who.valid() || !ENTITY::DOES_ENTITY_EXIST(who) || ENTITY::IS_ENTITY_DEAD(who)) return false;
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(who, TRUE);
        return hotbox::flatDistance({at.x, at.y, at.z}, station.staff) < kNear;
    }

    Ped person_;
};
