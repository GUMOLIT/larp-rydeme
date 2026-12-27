// The delivery out in the world: the marker and the route, the bag in hand, and the customer at the door.
#pragma once
#include <string>

#include "sdk/inc/natives.h"
#include "../names.h"
#include "../rules/dash.h"

class Errand {
public:
    struct Wishes {
        bool route = true, bag = true, customers = true;
    };

    explicit Errand(Wishes wishes) : wishes_(wishes) {}

    std::string storeStreet, doorStreet;

    static Vector3 vec(dasher::Point p) { return {p.x, p.y, p.z}; }
    static dasher::Point point(Vector3 v) { return {v.x, v.y, v.z}; }

    static std::string streetAt(dasher::Point p) {
        Hash street = 0, crossing = 0;
        PATHFIND::GET_STREET_NAME_AT_COORD(vec(p), reinterpret_cast<Any>(&street), reinterpret_cast<Any>(&crossing));
        char name[96] = {};
        return street && textLabelGet(street, name, sizeof(name)) > 0 ? name : "";
    }

    void follow(dasher::Dash& dash, const dasher::World& world, Ped player) {
        const Leg leg = dash.hasFood() ? Leg::Door : dash.hasOrder() ? Leg::Store : Leg::None;
        if (leg != leg_) begin(leg, dash);
        if (leg != Leg::None) findPlace(dash, world);
        const bool onFoot = !PED::IS_PED_IN_ANY_VEHICLE(player, FALSE, FALSE, FALSE);
        carry(dash, player, leg == Leg::Door && onFoot && !bagIsDown_);
        if (leg == Leg::Door) meet(dash, world, player);
        tidyUp(world);
    }

    void lead(const dasher::Dash& dash) {
        dasher::Point target;
        if (dash.target(target)) TASK::SET_NEW_WAYPOINT(target.x, target.y, target.z, 0);
    }

    void putBagDown(const dasher::World& world, Ped player) {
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

    void handOver(const dasher::World& world) {
        remove(bag_);
        bagIsDown_ = true;
        customerDoneAt_ = world.seconds;
    }

private:
    enum class Leg { None, Store, Door };
    static constexpr float kLookFrom = 140;    // the ground this near is loaded
    static constexpr float kMayMove = 45;      // a better place is at most this far from the one on the map
    static constexpr float kCustomerFrom = 70;

    void begin(Leg leg, const dasher::Dash& dash) {
        if (marker_) mapMarkerRemove(marker_), marker_ = 0;
        if (leg != Leg::Door || leg_ == Leg::None) customerLeaves();
        if (leg == Leg::None) {
            if (wishes_.route) HUD::SET_WAYPOINT_OFF();
            remove(bag_);
        }
        leg_ = leg;
        placed_ = false;
        bagIsDown_ = false;
        customerDoneAt_ = -1;
        nextLookAt_ = 0;
        dasher::Point target;
        if (!dash.target(target)) return;
        storeStreet = streetAt(dash.offer().store), doorStreet = streetAt(dash.offer().door);
        constexpr uint32_t kLabel = names::joaat("larpdasher_marker");
        textLabelSet(kLabel, leg == Leg::Store ? dash.offer().shop().name : dash.offer().who().name);
        marker_ = mapMarkerAdd(vec(target), VH_MARKER_OBJECTIVE);
        if (marker_) mapMarkerColour(marker_, VH_MARKER_COLOUR_RED), mapMarkerName(marker_, kLabel);
        if (wishes_.route) lead(dash);
    }

    // The map only says about where the door is. Near it the game knows where a person can stand.
    void findPlace(dasher::Dash& dash, const dasher::World& world) {
        dasher::Point target;
        if (placed_ || world.seconds < nextLookAt_ || !dash.target(target) || flatDistance(world.player, target) > kLookFrom) return;
        nextLookAt_ = world.seconds + 1;
        Vector3 found;
        if (!PATHFIND::GET_SAFE_COORD_FOR_PED(vec(target), TRUE, reinterpret_cast<Any>(&found), 0)) return;
        const dasher::Point at = point(found);
        if (flatDistance(at, target) > kMayMove || std::fabs(at.z - target.z) > 12) return;
        placed_ = true;
        dash.placeTarget(at);
        if (marker_) mapMarkerMove(marker_, vec(at));
    }

    static const char* bagModel(dasher::Bag bag) {
        switch (bag) {
            case dasher::Bag::BurgerShot: return "prop_am_food_bag_bs_01a";
            case dasher::Bag::CluckinBell: return "prop_am_food_bag_cb_01a";
            case dasher::Bag::TacoBomb: return "prop_am_food_bag_tb_01a";
            case dasher::Bag::Waffles: return "prop_am_food_bag_hw_01a";
            case dasher::Bag::Paper: break;
        }
        return "prop_am_paper_bag_01a";
    }

    void carry(const dasher::Dash& dash, Ped player, bool wanted) {
        if (!wishes_.bag) return;
        if (bag_.valid() && !ENTITY::DOES_ENTITY_EXIST(bag_)) bag_ = {};
        if (!wanted) return remove(bag_);
        if (bag_.valid() || bagRefused_) return;
        const Vector3 at = ENTITY::GET_ENTITY_COORDS(player, TRUE);
        if (!spawnObject(names::name64(bagModel(dash.offer().shop().bag)), at, &bag_) && !spawnObject(names::name64("prop_am_paper_bag_01a"), at, &bag_)) {
            bag_ = {}, bagRefused_ = true;
            return;
        }
        ENTITY::ATTACH_ENTITY_TO_ENTITY(bag_, player, handOf(player), {0.06f, 0, -0.02f}, {}, FALSE, FALSE, FALSE, FALSE, 2);
    }

    static int handOf(Ped ped) {
        const int holder = PED::GET_PED_BONE_INDEX(ped, names::boneTag("PH_L_HAND"));
        return holder >= 0 ? holder : PED::GET_PED_BONE_INDEX(ped, names::boneTag("SKEL_L_HAND"));
    }

    void meet(const dasher::Dash& dash, const dasher::World& world, Ped player) {
        const bool waits = dash.offer().note().handoff == dasher::Handoff::HandItToMe;
        if (!wishes_.customers || !waits || !placed_ || flatDistance(world.player, dash.offer().door) > kCustomerFrom) return;
        if (customer_.valid() && !ENTITY::DOES_ENTITY_EXIST(customer_)) customer_ = {};
        if (!customer_.valid() && !customerRefused_) customerRefused_ = !callCustomer(dash);
        if (!customer_.valid() || world.seconds < nextTurnAt_) return;
        nextTurnAt_ = world.seconds + 2;
        TASK::TASK_TURN_PED_TO_FACE_ENTITY(customer_, player, 2000, 0, 0, 0);
    }

    bool callCustomer(const dasher::Dash& dash) {
        constexpr const char* kWomen[] = {"a_f_x_aa_genpoppoorrural_mixed_mixed_low_00", "a_f_x_aa_activewear_casual_mixed_mid_00",
                                          "a_f_x_aa_urbanredneck_mixed_mixed_mid_00", "a_f_x_aa_trailerpark_mixed_mixed_low_00",
                                          "a_f_m_aa_corporate_formal_mixed_high_00"};
        constexpr const char* kMen[] = {"a_m_x_aa_vicecityphony_mixed_mixed_mid_00", "a_m_x_aa_activewear_casual_mixed_mid_00",
                                        "a_m_y_aa_tourist_casual_mixed_mid_00", "a_m_x_aa_trailerpark_mixed_mixed_low_00",
                                        "a_m_x_aa_urbanredneck_mixed_mixed_mid_00"};
        const auto& who = dash.offer().who().woman ? kWomen : kMen;
        const int first = dash.offer().customer;
        for (int i = 0; i < 3; i++) {
            if (!spawnPed(names::name64(who[(first + i) % 5]), vec(dash.offer().door), 0, &customer_)) continue;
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

    void tidyUp(const dasher::World& world) {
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
    double nextLookAt_ = 0, nextTurnAt_ = 0, customerDoneAt_ = -1, leftAt_ = 0;
    Object bag_, left_;
    Ped customer_;
};
