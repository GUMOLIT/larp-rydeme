// The delivery out in the world: the marker and the route, the bag on the pickup table, and the customer.
#pragma once
#include <string>

#include "sdk/inc/natives.h"
#include "../names.h"
#include "../rules/driver.h"
#include "customer.h"
#include "neighbours.h"
#include "order_bag.h"
#include "prompt.h"
#include "route.h"
#include "street.h"

class Errand {
public:
    struct Wishes {
        bool guide = true, bag = true, customers = true;
    };

    explicit Errand(Wishes wishes) : wishes_(wishes) {}

    std::string storeStreet, doorStreet;

    static Vector3 vec(hotbox::Point p) { return {p.x, p.y, p.z}; }
    static hotbox::Point point(Vector3 v) { return {v.x, v.y, v.z}; }

    // Where the bag is now, for the rules.
    hotbox::Bag lookAtBag(const hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        if (!driver.hasOrder() || !wishes_.bag || bagRefused_) return hotbox::Bag::Unknown;
        if (!bag_.exists()) {
            if (leg_ == Leg::None || (leg_ == Leg::Store ? !placed_ : !world.onFoot)) return hotbox::Bag::Unknown;
            if (leg_ == Leg::Store && !(driver.stage() == hotbox::Page::AtStore && driver.orderReady())) return hotbox::Bag::Unknown;
            bagRefused_ = !(leg_ == Leg::Store ? bag_.stand(tableTop(), hotbox::Bag::Waiting) : bag_.stand(inFrontOf(player), hotbox::Bag::OnGround));
        }
        const hotbox::Bag where = bag_.look(player);
        return where == hotbox::Bag::OnGround && leg_ == Leg::Door && isAtDoor(driver) ? hotbox::Bag::AtDoor : where;
    }

    void follow(hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        const Leg leg = driver.hasFood() ? Leg::Door : driver.hasOrder() ? Leg::Store : Leg::None;
        if (leg != leg_) begin(leg, driver);
        clearTable(world);
        if (leg == Leg::None) return neighbours_.asUsual();
        findPlace(driver, world);
        if (leg == Leg::Door) followBag(driver, world), meet(driver, world, player);
        greetNeighbours(driver, world, player);
    }

    void lead(const hotbox::Driver& driver) {
        hotbox::Point target;
        if (driver.target(target)) route_.begin(vec(target));
    }

private:
    enum class Leg { None, Store, Door };
    static constexpr float kLookFrom = 140;     // the ground this near is loaded
    static constexpr float kMayMove = 45;       // a better place is at most this far from the one on the map
    static constexpr float kDoorstep = 2.5f;    // a front door stays where it is
    static constexpr float kAtDoor = 4;
    static constexpr float kCustomerFrom = 70;
    static constexpr float kTableHeight = 0.74f;
    static constexpr float kLeftBehind = 12;
    static constexpr float kYard = 25;

    void begin(Leg leg, const hotbox::Driver& driver) {
        if (marker_) mapMarkerRemove(marker_), marker_ = 0;
        customer_.leave();
        if (leg != Leg::Door) {
            if (leg_ == Leg::Door) bag_.letGo();
            else bag_.remove();
        }
        if (leg == Leg::None) route_.end();
        leg_ = leg;
        placed_ = bagRefused_ = bagIsBehind_ = false;
        nextLookAt_ = 0;
        hotbox::Point target;
        if (!driver.target(target)) return;
        storeStreet.clear(), doorStreet.clear();
        nameStreets(driver);
        constexpr uint32_t kLabel = names::joaat("larphotbox_marker");
        textLabelSet(kLabel, leg == Leg::Store ? driver.offer().shop().name : driver.offer().who().name);
        marker_ = mapMarkerAdd(vec(target), VH_MARKER_OBJECTIVE);
        if (marker_) mapMarkerName(marker_, kLabel);
        if (wishes_.guide) lead(driver);
    }

    // The game may not know the roads far away yet, so an unnamed street is asked for again on arrival.
    void nameStreets(const hotbox::Driver& driver) {
        if (storeStreet.empty()) storeStreet = street::nameNear(driver.offer().store);
        if (doorStreet.empty()) doorStreet = driver.offer().onCorner() ? street::cornerNear(driver.offer().door) : street::nameNear(driver.offer().door);
    }

    // The map only says about where it is. Near it the game knows where a person can stand.
    void findPlace(hotbox::Driver& driver, const hotbox::World& world) {
        hotbox::Point target;
        if (placed_ || world.seconds < nextLookAt_ || !driver.target(target) || flatDistance(world.player, target) > kLookFrom) return;
        nextLookAt_ = world.seconds + 1;
        nameStreets(driver);
        const bool isDoor = leg_ == Leg::Door && !driver.offer().onCorner();
        Vector3 found;
        const bool safe = PATHFIND::GET_SAFE_COORD_FOR_PED(vec(target), !isDoor, reinterpret_cast<Any>(&found), 0);
        const bool isBetter = safe && flatDistance(point(found), target) <= (isDoor ? kDoorstep : kMayMove) && std::fabs(found.z - target.z) < (isDoor ? 2.f : 12.f);
        if (!isBetter && !isDoor) return;
        placed_ = true;
        driver.placeTarget(isBetter ? point(found) : target);
        driver.target(target);
        if (marker_) mapMarkerMove(marker_, vec(target));
        if (wishes_.guide) lead(driver);
        if (leg_ == Leg::Store && wishes_.bag) setTable(vec(target));
    }

    void setTable(Vector3 at) {
        if (table_.valid() && ENTITY::DOES_ENTITY_EXIST(table_) && flatDistance(point(at), tableAt_) < 5) return;
        remove(table_);
        if (!spawnObject(names::name64("prop_am_table_plastic_folding_01a"), at, &table_)) return void(table_ = {});
        OBJECT::PLACE_OBJECT_ON_GROUND_PROPERLY(table_, FALSE, FALSE);
        ENTITY::FREEZE_ENTITY_POSITION(table_, TRUE);
        tableAt_ = point(at);
    }
    Vector3 tableTop() const {
        if (!table_.valid()) return vec(tableAt_);
        Vector3 top = ENTITY::GET_ENTITY_COORDS(table_, TRUE);
        top.z += kTableHeight;
        return top;
    }
    void clearTable(const hotbox::World& world) {
        if (table_.valid() && leg_ != Leg::Store && flatDistance(world.player, tableAt_) > 60) remove(table_);
    }

    static Vector3 inFrontOf(Ped player) {
        const float facing = ENTITY::GET_ENTITY_HEADING(player);
        Vector3 at = ENTITY::GET_ENTITY_COORDS(player, TRUE);
        at.x -= std::sin(facing) * 0.9f, at.y += std::cos(facing) * 0.9f;
        return at;
    }

    bool isAtDoor(const hotbox::Driver& driver) const {
        const Vector3 at = bag_.at();
        return flatDistance(point(at), driver.offer().door) < kAtDoor && std::fabs(at.z - driver.offer().door.z) < 2.5f;
    }

    // An order left on the way is the next place to go to.
    void followBag(const hotbox::Driver& driver, const hotbox::World& world) {
        const bool behind = world.bag == hotbox::Bag::OnGround && flatDistance(world.player, point(bag_.at())) > (bagIsBehind_ ? 3 : kLeftBehind);
        if (behind == bagIsBehind_ || !marker_) return;
        bagIsBehind_ = behind;
        const Vector3 to = behind ? bag_.at() : vec(driver.offer().door);
        mapMarkerMove(marker_, to);
        if (wishes_.guide) route_.begin(to);
    }

    void meet(const hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        if (!wishes_.customers || !placed_ || !hotbox::inPerson(driver.offer().note().handoff)) return void(give_.offer(false));
        if (flatDistance(world.player, driver.offer().door) < kCustomerFrom) customer_.come(driver.offer(), vec(driver.offer().door));
        const bool canGive = world.bag == hotbox::Bag::InHand && world.onFoot && driver.stage() == hotbox::Page::AtCustomer;
        if (give_.offer(canGive && customer_.isWithReachOf(player))) bag_.giveTo(customer_.ped());
        else customer_.faceSometimes(player, world.seconds);
    }

    void greetNeighbours(const hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        const bool delivers = leg_ == Leg::Door && world.onFoot && flatDistance(world.player, driver.offer().door) < kYard &&
                              !PED::IS_PED_IN_MELEE_COMBAT(player) && !PED::IS_PED_SHOOTING(player);
        if (delivers) neighbours_.letIn(player, vec(driver.offer().door), world.seconds);
        else neighbours_.asUsual();
    }

    static void remove(Object& thing) {
        if (thing.valid() && ENTITY::DOES_ENTITY_EXIST(thing)) ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&thing));
        thing = {};
    }

    Wishes wishes_;
    Route route_;
    Leg leg_ = Leg::None;
    int marker_ = 0;
    bool placed_ = false, bagRefused_ = false, bagIsBehind_ = false;
    double nextLookAt_ = 0;
    OrderBag bag_;
    CustomerPed customer_;
    Neighbours neighbours_;
    Object table_;
    hotbox::Point tableAt_;
    Prompt give_{"larphotbox_give", "Hand Over"};
};
