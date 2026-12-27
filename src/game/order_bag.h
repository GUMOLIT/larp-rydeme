// The paper bag of an order, as a thing the game's own carrying knows: picked up, held, put down, taken into a car and
// stowed in a trunk.
#pragma once
#include <windows.h>

#include <cmath>
#include <string>

#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"
#include "../names.h"
#include "../rules/driver.h"

class OrderBag {
public:
    bool exists() const { return bag_.valid() && ENTITY::DOES_ENTITY_EXIST(bag_); }
    Vector3 at() const { return ENTITY::GET_ENTITY_COORDS(bag_, TRUE); }

    // FALSE when the game has no such bag for us, and the order goes on without one.
    bool stand(Vector3 place, hotbox::Bag as) {
        if (!spawnObject(names::name64(kModel), place, &bag_) || !beCarriable()) return remove(), false;
        remember(bag_);
        where_ = as;
        return true;
    }

    // Where the bag is now. Carrying, putting down, cars and trunks are the game's own work.
    hotbox::Bag look(Ped player) {
        if (!exists()) return forget(), hotbox::Bag::Unknown;
        if (where_ == hotbox::Bag::Given) return where_;
        if (where_ != hotbox::Bag::Waiting) takeOver(PED::_GET_FIRST_ENTITY_PED_IS_CARRYING(player));
        if (isHeldBy(player)) where_ = hotbox::Bag::InHand;
        else if (where_ != hotbox::Bag::Waiting) where_ = isInCar() ? hotbox::Bag::InTrunk : hotbox::Bag::OnGround;
        return where_;
    }

    void giveTo(Ped person) {
        PED::DETACH_CARRIABLE_ENTITY(bag_, FALSE, FALSE);
        putInHandOf(person);
        where_ = hotbox::Bag::Given;
    }

    // Leaves the bag in the world without us.
    void letGo() {
        if (exists()) ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&bag_));
        forget();
    }

    void remove() {
        if (bag_.valid() && ENTITY::DOES_ENTITY_EXIST(bag_)) {
            if (ENTITY::IS_ENTITY_ATTACHED(bag_)) PED::DETACH_CARRIABLE_ENTITY(bag_, FALSE, FALSE);
            ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&bag_));
        }
        forget();
    }

    // A reload of the plugins forgets the bag but leaves it in the world, so the process keeps its handle.
    static void removeForgotten() {
        wchar_t kept[64] = {};
        Object bag;
        if (GetEnvironmentVariableW(kKept, kept, 64) && swscanf(kept, L"%llu %llu", &bag.a, &bag.b) == 2 && ENTITY::DOES_ENTITY_EXIST(bag)) {
            PED::DETACH_CARRIABLE_ENTITY(bag, FALSE, FALSE);
            ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&bag));
        }
        SetEnvironmentVariableW(kKept, nullptr);
    }

private:
    static constexpr const char* kModel = "prop_am_con_bag_player_store_01a";
    static constexpr uint32_t kFromTrunk = 0x15fbf1ce;  // the model of a "Grocery Bag" that a trunk hands out
    static constexpr wchar_t kKept[] = L"LARPHOTBOX_BAG";
    static constexpr Hash kUnderTheArm = 390585735;  // how the game's own grocery bags are carried
    static constexpr Hash kLeftArm = static_cast<Hash>(-914080701);

    bool beCarriable() {
        for (int i = 0; i < 40; i++, scriptWait(0)) {
            TASK::_REQUEST_CARRIABLE_CONFIG(kUnderTheArm, bag_);
            if (!TASK::_HAS_REQUESTED_CARRIABLE_CONFIG_LOADED(kUnderTheArm, bag_)) continue;
            TASK::TASK_CARRIABLE(bag_, kUnderTheArm, {}, 0, 0);
            nameIt();
            return true;
        }
        return false;
    }

    // A trunk keeps bags as items of its own: it hands out a new bag, and ours still lies inside or fell out on the way.
    void takeOver(Entity held) {
        if (!held.valid() || held == bag_ || !ENTITY::DOES_ENTITY_EXIST(held) || static_cast<uint32_t>(ENTITY::GET_ENTITY_MODEL(held)) != kFromTrunk) return;
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(held, TRUE, TRUE);
        ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&bag_));
        bag_ = held;
        nameIt();
        remember(bag_);
    }

    void nameIt() const {
        constexpr uint32_t kLabel = names::joaat("larphotbox_bag");
        textLabelSet(kLabel, "Hotbox Order");
        for (int kind = 0; kind < 8; kind++) ENTITY::VI_SET_ENTITY_INTERACTION_PROMPT_LABEL(bag_, kind, kLabel);
    }

    bool isHeldBy(Ped person) const { return PED::_GET_FIRST_ENTITY_PED_IS_CARRYING(person) == bag_; }
    // The game keeps a stowed bag as a loose thing in the trunk or on the bed, so its place tells.
    bool isInCar() const {
        const Vector3 place = at();
        Entity cars[3];
        const int found = worldGetNear(VH_WORLD_VEHICLES, &place, 5, cars, 3);
        for (int i = 0; i < found && i < 3; i++) {
            const Vector3 from = ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(cars[i], place);
            constexpr float kHalfWidth = 1.2f, kTail = 4, kAboveRoad = -0.25f, kRoof = 1.6f;
            if (std::fabs(from.x) < kHalfWidth && std::fabs(from.y) < kTail && from.z > kAboveRoad && from.z < kRoof) return true;
        }
        return false;
    }

    void putInHandOf(Ped person) { TASK::TASK_CARRIABLE(bag_, kUnderTheArm, person, kLeftArm, 0); }

    void forget() {
        bag_ = {};
        where_ = hotbox::Bag::Unknown;
        SetEnvironmentVariableW(kKept, nullptr);
    }

    static void remember(const Object& bag) {
        SetEnvironmentVariableW(kKept, (std::to_wstring(bag.a) + L" " + std::to_wstring(bag.b)).c_str());
    }

    Object bag_;
    hotbox::Bag where_ = hotbox::Bag::Unknown;
};
