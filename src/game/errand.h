// The delivery out in the world: the marker and the route, the bag in hand, and the customer at the door.
#pragma once
#include <string>

#include "sdk/inc/natives.h"
#include "../names.h"
#include "../rules/driver.h"
#include "street.h"

class Errand {
public:
    struct Wishes {
        bool route = true, bag = true, customers = true;
    };

    explicit Errand(Wishes wishes) : wishes_(wishes) {}

    void removeForgottenBag() {
        wchar_t kept[64] = {};
        Object bag;
        if (GetEnvironmentVariableW(kBagHandle, kept, 64) && swscanf(kept, L"%llu %llu", &bag.a, &bag.b) == 2) remove(bag);
        SetEnvironmentVariableW(kBagHandle, nullptr);
    }

    std::string storeStreet, doorStreet;

    static Vector3 vec(hotbox::Point p) { return {p.x, p.y, p.z}; }
    static hotbox::Point point(Vector3 v) { return {v.x, v.y, v.z}; }

    void follow(hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        const Leg leg = driver.hasFood() ? Leg::Door : driver.hasOrder() ? Leg::Store : Leg::None;
        if (leg != leg_) begin(leg, driver);
        if (leg != Leg::None) findPlace(driver, world);
        carry(player, leg == Leg::Door && world.onFoot && !bagIsDown_);
        if (leg == Leg::Door) meet(driver, world, player);
        tidyUp(world);
    }

    void lead(const hotbox::Driver& driver) {
        hotbox::Point target;
        if (driver.target(target)) TASK::SET_NEW_WAYPOINT(target.x, target.y, target.z, 0);
    }

    void putBagDown(const hotbox::World& world, Ped player) {
        if (!bag_.valid()) return;
        ENTITY::DETACH_ENTITY(bag_, TRUE, TRUE);
        const float facing = ENTITY::GET_ENTITY_HEADING(player);
        Vector3 at = ENTITY::GET_ENTITY_COORDS(player, TRUE);
        at.x -= std::sin(facing) * 0.9f, at.y += std::cos(facing) * 0.9f;
        ENTITY::SET_ENTITY_COORDS(bag_, at, FALSE, FALSE, FALSE, TRUE, 0);
        OBJECT::PLACE_OBJECT_ON_GROUND_PROPERLY(bag_, FALSE, FALSE);
        left_ = bag_, leftAt_ = world.seconds;
        bag_ = {};
        bagIsDown_ = true;
    }

private:
    enum class Leg { None, Store, Door };
    static constexpr float kLookFrom = 140;    // the ground this near is loaded
    static constexpr float kMayMove = 45;      // a better place is at most this far from the one on the map
    static constexpr float kCustomerFrom = 70;

    void begin(Leg leg, const hotbox::Driver& driver) {
        if (marker_) mapMarkerRemove(marker_), marker_ = 0;
        if (leg != Leg::Door || leg_ == Leg::None) customerLeaves();
        if (leg == Leg::None) {
            if (wishes_.route) HUD::SET_WAYPOINT_OFF();
            remove(bag_);
        }
        leg_ = leg;
        placed_ = false;
        bagIsDown_ = false;
        bagRefused_ = false;
        nextLookAt_ = 0;
        hotbox::Point target;
        if (!driver.target(target)) return;
        storeStreet.clear(), doorStreet.clear();
        nameStreets(driver);
        constexpr uint32_t kLabel = names::joaat("larphotbox_marker");
        textLabelSet(kLabel, leg == Leg::Store ? driver.offer().shop().name : driver.offer().who().name);
        marker_ = mapMarkerAdd(vec(target), VH_MARKER_OBJECTIVE);
        if (marker_) mapMarkerColour(marker_, VH_MARKER_COLOUR_RED), mapMarkerName(marker_, kLabel);
        if (wishes_.route) lead(driver);
    }

    // The game may not know the roads far away yet, so an unnamed street is asked for again on arrival.
    void nameStreets(const hotbox::Driver& driver) {
        if (storeStreet.empty()) storeStreet = street::nameNear(driver.offer().store);
        if (doorStreet.empty()) doorStreet = street::nameNear(driver.offer().door);
    }

    // The map only says about where the door is. Near it the game knows where a person can stand.
    void findPlace(hotbox::Driver& driver, const hotbox::World& world) {
        hotbox::Point target;
        if (placed_ || world.seconds < nextLookAt_ || !driver.target(target) || flatDistance(world.player, target) > kLookFrom) return;
        nextLookAt_ = world.seconds + 1;
        nameStreets(driver);
        Vector3 found;
        if (!PATHFIND::GET_SAFE_COORD_FOR_PED(vec(target), TRUE, reinterpret_cast<Any>(&found), 0)) return;
        const hotbox::Point at = point(found);
        if (flatDistance(at, target) > kMayMove || std::fabs(at.z - target.z) > 12) return;
        placed_ = true;
        driver.placeTarget(at);
        if (marker_) mapMarkerMove(marker_, vec(at));
    }

    void carry(Ped player, bool wanted) {
        if (!wishes_.bag) return;
        if (bag_.valid() && !ENTITY::DOES_ENTITY_EXIST(bag_)) bag_ = {};
        if (!wanted) return remove(bag_);
        if (bag_.valid() || bagRefused_) return;
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(player, TRUE);
        if (!spawnObject(names::name64("prop_am_food_bag_hotbox_01a"), at, &bag_) && !spawnObject(names::name64("prop_am_paper_bag_01a"), at, &bag_)) {
            bag_ = {}, bagRefused_ = true;
            return;
        }
        remember(bag_);
        ENTITY::ATTACH_ENTITY_TO_ENTITY(bag_, player, handOf(player), {0.06f, 0, -0.02f}, {}, FALSE, FALSE, FALSE, FALSE, 2);
    }

    // A reload of the plugins forgets the bag but leaves it in the hand, so the process keeps its handle.
    static constexpr wchar_t kBagHandle[] = L"LARPHOTBOX_BAG";
    static void remember(const Object& bag) {
        SetEnvironmentVariableW(kBagHandle, (std::to_wstring(bag.a) + L" " + std::to_wstring(bag.b)).c_str());
    }

    static int handOf(Ped ped) {
        const int holder = PED::GET_PED_BONE_INDEX(ped, names::boneTag("PH_L_HAND"));
        return holder >= 0 ? holder : PED::GET_PED_BONE_INDEX(ped, names::boneTag("SKEL_L_HAND"));
    }

    void meet(const hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        const bool waits = driver.offer().note().handoff == hotbox::Handoff::HandItToMe;
        if (!wishes_.customers || !waits || !placed_ || flatDistance(world.player, driver.offer().door) > kCustomerFrom) return;
        if (customer_.valid() && !ENTITY::DOES_ENTITY_EXIST(customer_)) customer_ = {};
        if (!customer_.valid() && !customerRefused_) customerRefused_ = !callCustomer(driver);
        if (!customer_.valid() || world.seconds < nextTurnAt_) return;
        nextTurnAt_ = world.seconds + 2;
        TASK::TASK_TURN_PED_TO_FACE_ENTITY(customer_, player, 2000, 0, 0, 0);
    }

    bool callCustomer(const hotbox::Driver& driver) {
        constexpr const char* kWomen[] = {"a_f_x_aa_genpoppoorrural_mixed_mixed_low_00", "a_f_x_aa_activewear_casual_mixed_mid_00",
                                          "a_f_x_aa_urbanredneck_mixed_mixed_mid_00", "a_f_x_aa_trailerpark_mixed_mixed_low_00",
                                          "a_f_m_aa_corporate_formal_mixed_high_00"};
        constexpr const char* kMen[] = {"a_m_x_aa_vicecityphony_mixed_mixed_mid_00", "a_m_x_aa_activewear_casual_mixed_mid_00",
                                        "a_m_y_aa_tourist_casual_mixed_mid_00", "a_m_x_aa_trailerpark_mixed_mixed_low_00",
                                        "a_m_x_aa_urbanredneck_mixed_mixed_mid_00"};
        const auto& who = driver.offer().who().woman ? kWomen : kMen;
        const int first = driver.offer().customer;
        for (int i = 0; i < 3; i++) {
            if (!spawnPed(names::name64(who[(first + i) % 5]), vec(driver.offer().door), 0, &customer_)) continue;
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(customer_, TRUE);
            return true;
        }
        customer_ = {};
        return false;
    }

    void customerLeaves() {
        customerRefused_ = false;
        if (!customer_.valid()) return;
        if (ENTITY::DOES_ENTITY_EXIST(customer_)) {
            PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(customer_, FALSE);
            TASK::TASK_WANDER_STANDARD(customer_, 10, 10);
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&customer_));
        }
        customer_ = {};
    }

    void tidyUp(const hotbox::World& world) {
        if (!left_.valid() || world.seconds - leftAt_ < 90) return;
        remove(left_);
    }

    static void remove(Object& thing) {
        if (thing.valid() && ENTITY::DOES_ENTITY_EXIST(thing)) ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&thing));
        thing = {};
    }

    Wishes wishes_;
    Leg leg_ = Leg::None;
    int marker_ = 0;
    bool placed_ = false, bagIsDown_ = false, bagRefused_ = false, customerRefused_ = false;
    double nextLookAt_ = 0, nextTurnAt_ = 0, leftAt_ = 0;
    Object bag_, left_;
    Ped customer_;
};
