// The person who ordered: waits at the front door or on the corner, and takes the bag.
#pragma once
#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"
#include "../names.h"
#include "../rules/offer.h"
#include "speech.h"

class CustomerPed {
public:
    bool isHere() const { return ped_.valid() && ENTITY::DOES_ENTITY_EXIST(ped_); }
    Ped ped() const { return ped_; }

    void come(const hotbox::Offer& offer, Vector3 door) {
        if (!isHere() && !refused_) refused_ = !spawn(offer, door);
    }

    void lookOutFor(Ped player, double seconds) {
        if (!isHere()) return;
        if (!hasGreeted_ && isWithin(player, kGreets)) hasGreeted_ = true, speech::say(ped_, player, speech::kHello);
        if (seconds < nextTurnAt_ || !isWithin(player, kNotices)) return;
        nextTurnAt_ = seconds + 2;
        TASK::TASK_TURN_PED_TO_FACE_ENTITY(ped_, player, 2000, 0, 0, 0);
    }

    bool isWithReachOf(Ped player) const { return isWithin(player, kReaches); }

    void take(Ped player, bool isFine) const { speech::say(ped_, player, isFine ? speech::kThanks : speech::kAnnoyed); }

    void leave() {
        refused_ = hasGreeted_ = false;
        if (isHere()) {
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped_, FALSE);
            TASK::TASK_WANDER_STANDARD(ped_, 10, 10);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&ped_));
        }
        ped_ = {};
    }

private:
    static constexpr float kNotices = 25, kGreets = 6, kReaches = 2.2f;

    bool isWithin(Ped player, float metres) const {
        if (!isHere() || ENTITY::IS_ENTITY_DEAD(ped_)) return false;
        const Vector3 a = ENTITY::GET_ENTITY_COORDS(ped_, TRUE), b = ENTITY::GET_ENTITY_COORDS(player, TRUE);
        return std::hypot(a.x - b.x, a.y - b.y) < metres && std::fabs(a.z - b.z) < 1.5f;
    }

    bool spawn(const hotbox::Offer& offer, Vector3 to) {
        constexpr const char* kWomen[] = {"a_f_x_aa_genpoppoorrural_mixed_mixed_low_00", "a_f_x_aa_activewear_casual_mixed_mid_00",
                                          "a_f_x_aa_urbanredneck_mixed_mixed_mid_00", "a_f_x_aa_trailerpark_mixed_mixed_low_00",
                                          "a_f_m_aa_corporate_formal_mixed_high_00"};
        constexpr const char* kMen[] = {"a_m_x_aa_vicecityphony_mixed_mixed_mid_00", "a_m_x_aa_activewear_casual_mixed_mid_00",
                                        "a_m_y_aa_tourist_casual_mixed_mid_00", "a_m_x_aa_trailerpark_mixed_mixed_low_00",
                                        "a_m_x_aa_urbanredneck_mixed_mixed_mid_00"};
        const auto& who = offer.who().woman ? kWomen : kMen;
        for (int i = 0; i < 3; i++) {
            if (!spawnPed(names::name64(who[(offer.customer + i) % 5]), to, offer.facing, &ped_)) continue;
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped_, TRUE);
            return true;
        }
        ped_ = {};
        return false;
    }

    Ped ped_;
    bool refused_ = false, hasGreeted_ = false;
    double nextTurnAt_ = 0;
};
