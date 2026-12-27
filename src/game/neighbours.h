// The people who live where an order goes. They let a courier on their doorstep: the game has them fight whoever lingers there.
#pragma once
#include <algorithm>
#include <vector>

#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"
#include "../rules/welcome.h"

class Neighbours {
public:
    void letIn(Ped courier, Vector3 door, double seconds) {
        if (seconds < nextLookAt_) return;
        nextLookAt_ = seconds + 0.5;
        Entity around[32];
        const int found = std::min(worldGetNear(VH_WORLD_PEDS, &door, hotbox::Welcome::kYard, around, 32), 32);
        for (int i = 0; i < found; i++) {
            const Ped who = around[i];
            if (who == courier || knows(who) || !PED::IS_PED_HUMAN(who) || PED::IS_PED_IN_COMBAT(who, courier) || PED::_GET_BLOCKING_OF_NON_TEMPORARY_EVENTS(who)) continue;
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(who, TRUE);
            calm_.push_back(who);
        }
    }

    void asUsual() {
        for (const Ped who : calm_)
            if (ENTITY::DOES_ENTITY_EXIST(who)) PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(who, FALSE);
        calm_.clear();
    }

private:
    bool knows(Ped who) const { return std::find(calm_.begin(), calm_.end(), who) != calm_.end(); }

    std::vector<Ped> calm_;
    double nextLookAt_ = 0;
};
