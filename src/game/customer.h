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

    // Who is late comes to the door from a place beside the house that the player isn't looking at.
    void come(const hotbox::Offer& offer, Vector3 door, bool isLate, double seconds) {
        if (isHere() || refused_) return;
        refused_ = !spawn(offer, isLate ? outOfSight(door, offer.facing) : door);
        if (refused_ || !isLate) return;
        arrivesBy_ = seconds + kPatience;
        TASK::TASK_GO_TO_COORD_ANY_MEANS(ped_, door, kWalk, {}, FALSE, 0, -1.0f);
    }

    void lookOutFor(Ped player, Vector3 door, double seconds) {
        if (!isHere()) return;
        if (arrivesBy_ && !isAt(door) && !isWithin(player, kReaches)) {
            if (seconds < arrivesBy_ || (CAM::IS_SPHERE_VISIBLE(door, 1) && seconds < arrivesBy_ + kPatience)) return;
            ENTITY::SET_ENTITY_COORDS(ped_, door, FALSE, FALSE, FALSE, TRUE, 0);  // the way was blocked
        }
        if (arrivesBy_) arrivesBy_ = 0, TASK::CLEAR_PED_TASKS(ped_, TRUE, FALSE);
        if (!hasGreeted_ && isWithin(player, kGreets)) hasGreeted_ = true, speech::say(ped_, player, speech::kHello);
        if (seconds < nextTurnAt_) return;
        nextTurnAt_ = seconds + 2;
        TASK::TASK_TURN_PED_TO_FACE_ENTITY(ped_, player, 2000, 0, 0, 0);
    }

    bool isWithReachOf(Ped player) const { return isWithin(player, kReaches); }

    void take(Ped player, bool isFine) const { speech::say(ped_, player, isFine ? speech::kThanks : speech::kAnnoyed); }

    void leave() {
        refused_ = hasGreeted_ = false;
        arrivesBy_ = 0;
        if (isHere()) {
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped_, FALSE);
            TASK::TASK_WANDER_STANDARD(ped_, 10, 10);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&ped_));
        }
        ped_ = {};
    }

private:
    static constexpr float kWalk = 1, kGreets = 6, kReaches = 2.2f;
    static constexpr double kPatience = 15;

    // Along the front of the house, then further out, and behind it last: there may be no way from there.
    static Vector3 outOfSight(Vector3 door, float facing) {
        constexpr float kAway = 9, kTurns[] = {90, 270, 60, 300, 30, 330, 120, 240, 180};
        Vector3 best = door;
        for (const float turn : kTurns) {
            const float angle = facing + turn * 0.0174533f;
            Vector3 found;
            const Vector3 look{door.x - kAway * std::sin(angle), door.y + kAway * std::cos(angle), door.z};
            if (!PATHFIND::GET_SAFE_COORD_FOR_PED(look, FALSE, reinterpret_cast<Any>(&found), 0)) continue;
            if (std::hypot(found.x - look.x, found.y - look.y) > 4 || std::fabs(found.z - door.z) > 1.5f) continue;
            best = found;
            if (!CAM::IS_SPHERE_VISIBLE(found, 1)) break;
        }
        return best;
    }

    bool isAt(Vector3 door) const {
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(ped_, TRUE);
        return std::hypot(at.x - door.x, at.y - door.y) < 1;
    }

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
    double nextTurnAt_ = 0, arrivesBy_ = 0;
};
