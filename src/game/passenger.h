// The person who ordered the ride: waits, gets in at the back, sits through it, and walks off.
#pragma once
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"
#include "../names.h"
#include "../rules/ride.h"
#include "../rules/seats.h"
#include "log.h"
#include "speech.h"

namespace car {

inline bool exists(Entity vehicle) { return vehicle.valid() && ENTITY::DOES_ENTITY_EXIST(vehicle); }

inline rydeme::Point seenFrom(Entity vehicle, Vector3 place) {
    const Vector3 v = ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(vehicle, place);
    return {v.x, v.y, v.z};
}

inline std::vector<rydeme::Place> places(Entity vehicle, Ped who) {
    std::vector<rydeme::Place> all;
    for (int seat = 0, count = std::min(VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(vehicle), 9); seat < count; seat++) {
        const Vector3 entry = _UNNAMED::VI_GET_ENTRY_POINT_POSITION_FOR_SEAT(who, vehicle, seat);
        const bool isKnown = entry.x != 0 || entry.y != 0, isWarp = _UNNAMED::IS_SEAT_WARP_ONLY(vehicle, seat) != FALSE;
        all.push_back({seat, isKnown && !isWarp ? seenFrom(vehicle, entry) : rydeme::Point{}, VEHICLE::IS_VEHICLE_SEAT_FREE(vehicle, seat) != FALSE});
    }
    return all;
}

inline std::optional<int> bestSeat(Entity vehicle, Ped who) {
    constexpr int kFourDoorsAndMore = 5;  // the hood and the trunk count as doors
    return rydeme::seatFor(places(vehicle, who), seenFrom(vehicle, ENTITY::GET_ENTITY_COORDS(who, TRUE)), VEHICLE::GET_NUMBER_OF_VEHICLE_DOORS(vehicle) >= kFourDoorsAndMore);
}

// One is enough to work with.
inline int freeSeats(Entity vehicle, Ped who) { return bestSeat(vehicle, who).has_value(); }

}  // namespace car

class Passenger {
public:
    bool isHere() const { return ped_.valid() && ENTITY::DOES_ENTITY_EXIST(ped_); }
    bool wasRefused() const { return refused_; }
    bool isDead() const { return isHere() && ENTITY::IS_ENTITY_DEAD(ped_); }
    bool isIn(Entity vehicle) const { return isHere() && car::exists(vehicle) && PED::IS_PED_IN_VEHICLE(ped_, vehicle, FALSE, FALSE, TRUE); }
    bool isInAny() const { return isHere() && PED::IS_PED_IN_ANY_VEHICLE(ped_, FALSE, FALSE, FALSE); }
    bool isBoarding() const { return seat_.has_value(); }
    rydeme::Point at() const {
        const Vector3 p = ENTITY::GET_ENTITY_COORDS(ped_, TRUE);
        return {p.x, p.y, p.z};
    }

    void come(const rydeme::Ride& ride, Vector3 to, float facing) {
        if (!isHere() && !refused_) refused_ = !spawn(ride, to, facing);
    }

    void lookOutFor(Ped player, double seconds) {
        if (!isHere() || seconds < nextTurnAt_) return;
        nextTurnAt_ = seconds + 2;
        TASK::TASK_TURN_PED_TO_FACE_ENTITY(ped_, player, 2000, 0, 0, 0);
    }

    // Walks to the door, then opens it and sits down. The game may turn down the order to get in, so walking up is a step of
    // its own, and who stands at the door and still can't get in is put on the seat.
    void getIn(Entity vehicle, double seconds) {
        if (!isHere() || isIn(vehicle)) return;
        if (!isBoarding()) {
            seat_ = car::bestSeat(vehicle, ped_);
            if (!seat_) return;
            boardsSince_ = seconds, asksAgainAt_ = 0, entersSince_ = -1;
            constexpr int kUnlocked = 1;
            if (VEHICLE::GET_VEHICLE_DOOR_LOCK_STATUS(vehicle) > kUnlocked) VEHICLE::SET_VEHICLE_DOORS_LOCKED(vehicle, kUnlocked);
        }
        const Vector3 door = doorOf(vehicle);
        const float away = rydeme::flatDistance(at(), {door.x, door.y, door.z});
        if (entersSince_ < 0) {
            if (away > kAtDoor && seconds - boardsSince_ < kLongestWalk) return walkTo(door, seconds);
            entersSince_ = seconds;
            constexpr int kNoLimit = -1, kGoOn = 1;
            constexpr float kWalk = 1;
            return TASK::TASK_ENTER_VEHICLE(ped_, vehicle, kNoLimit, *seat_, kWalk, kGoOn);
        }
        const double tried = seconds - entersSince_;
        if (tried < kOpensDoor || (tried < 2 * kOpensDoor && PED::IS_PED_GETTING_INTO_A_VEHICLE(ped_))) return;
        log("The passenger can't get in and is put on the seat.");
        entersSince_ = seconds;
        PED::SET_PED_INTO_VEHICLE(ped_, vehicle, *seat_);
    }

    // The car drove off, or there is no seat.
    void stay() {
        if (!isBoarding()) return;
        seat_.reset();
        if (isHere() && !isInAny()) TASK::CLEAR_PED_TASKS(ped_, TRUE, FALSE);
    }

    // In the car. Someone who hangs on to the outside after all is put on the seat in front.
    void sit(Entity vehicle) {
        if (!isBoarding()) return;
        seat_.reset();
        const std::vector<rydeme::Place> places = car::places(vehicle, ped_);
        const rydeme::Point here = car::seenFrom(vehicle, ENTITY::GET_ENTITY_COORDS(ped_, TRUE));
        const bool isInside = places.empty() || rydeme::isInside(places.front().entry, here);
        if (isInside || !places.front().isFree) return;
        log("The passenger hangs on to the outside and is put on the seat in front.");
        PED::SET_PED_INTO_VEHICLE(ped_, vehicle, rydeme::kFrontSeat);
    }

    void getOut(double seconds) {
        if (!isInAny()) return;
        if (getsOutSince_ < 0) {
            getsOutSince_ = seconds;
            return TASK::TASK_LEAVE_ANY_VEHICLE(ped_, 0, 0);
        }
        if (seconds - getsOutSince_ < kGetsOut) return;
        log("The passenger didn't get out and is taken out.");
        getsOutSince_ = seconds;
        TASK::CLEAR_PED_TASKS_IMMEDIATELY(ped_, FALSE, FALSE);
    }

    void say(Ped player, uint32_t occasion) const {
        if (isHere() && !isDead()) speech::say(ped_, player, occasion);
    }

    // On their own again: they get out first if they have to.
    void leave() {
        if (isHere()) {
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped_, FALSE);
            if (isInAny()) TASK::TASK_LEAVE_ANY_VEHICLE(ped_, 0, 0);
            else if (!isDead()) TASK::TASK_WANDER_STANDARD(ped_, 10, 10);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&ped_));
        }
        *this = {};
    }

private:
    static constexpr double kAsksAgain = 10, kLongestWalk = 45, kOpensDoor = 7, kGetsOut = 8;
    static constexpr float kAtDoor = 1.3f;

    Vector3 doorOf(Entity vehicle) const {
        const Vector3 door = _UNNAMED::VI_GET_ENTRY_POINT_POSITION_FOR_SEAT(ped_, vehicle, *seat_);
        return door.x == 0 && door.y == 0 ? ENTITY::GET_ENTITY_COORDS(vehicle, TRUE) : door;
    }

    // Asked again only when the car has moved or it takes long: each time they stop for a moment.
    void walkTo(Vector3 door, double seconds) {
        const rydeme::Point to{door.x, door.y, door.z};
        if (seconds < asksAgainAt_ && rydeme::flatDistance(to, walksTo_) < 1) return;
        asksAgainAt_ = seconds + kAsksAgain, walksTo_ = to;
        constexpr float kStroll = 1;
        TASK::TASK_GO_TO_COORD_ANY_MEANS(ped_, door, kStroll, Entity{}, FALSE, 0, -1);
    }

    bool spawn(const rydeme::Ride& ride, Vector3 to, float facing) {
        constexpr const char* kWomen[] = {"a_f_x_aa_genpoppoorrural_mixed_mixed_low_00", "a_f_x_aa_activewear_casual_mixed_mid_00",
                                          "a_f_x_aa_urbanredneck_mixed_mixed_mid_00", "a_f_x_aa_trailerpark_mixed_mixed_low_00",
                                          "a_f_m_aa_corporate_formal_mixed_high_00"};
        constexpr const char* kMen[] = {"a_m_x_aa_vicecityphony_mixed_mixed_mid_00", "a_m_x_aa_activewear_casual_mixed_mid_00",
                                        "a_m_y_aa_tourist_casual_mixed_mid_00", "a_m_x_aa_trailerpark_mixed_mixed_low_00",
                                        "a_m_x_aa_urbanredneck_mixed_mixed_mid_00"};
        const bool isWoman = ride.who().woman;
        const int first = ride.product == rydeme::Product::Premium && isWoman ? 4 : ride.person;
        for (int i = 0; i < 3; i++) {
            if (!spawnPed(names::name64((isWoman ? kWomen : kMen)[(first + i) % 5]), to, facing, &ped_)) continue;
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(ped_, TRUE);  // a crash or a shot doesn't make them jump out
            // Ours: someone of the street's own crowd would go back to what the crowd does, whatever we ask of them.
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(ped_, TRUE, TRUE);
            char where[64];
            std::snprintf(where, sizeof(where), "A passenger waits at (%.0f, %.0f, %.0f).", to.x, to.y, to.z);
            log(where);
            return true;
        }
        ped_ = {};
        return false;
    }

    Ped ped_;
    bool refused_ = false;
    std::optional<int> seat_;  // the one they are getting on
    rydeme::Point walksTo_;
    double nextTurnAt_ = 0, asksAgainAt_ = 0, boardsSince_ = 0, entersSince_ = -1, getsOutSince_ = -1;
};
