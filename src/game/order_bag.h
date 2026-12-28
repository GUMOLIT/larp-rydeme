// The paper bag of an order. Picking up, holding, putting down, cars and trunks are the game's own work: a stowed bag
// leaves the world and becomes an item of the car, and taking it out makes a new bag.
#pragma once
#include <windows.h>

#include <string>

#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"
#include "../names.h"
#include "../rules/driver.h"
#include "bag_skin.h"

class OrderBag {
public:
    // In the world, or stowed in a car that is still there.
    bool isSomewhere() const { return isThing() || (where_ == hotbox::Bag::InTrunk && ENTITY::DOES_ENTITY_EXIST(car_)); }
    Vector3 at() const { return ENTITY::GET_ENTITY_COORDS(isThing() ? static_cast<Entity>(bag_) : static_cast<Entity>(car_), TRUE); }

    // FALSE when the game has no such bag for us, and the order goes on without one.
    bool stand(Vector3 place, hotbox::Bag as) {
        if (!spawnObject(names::name64(kModel), place, &bag_) || !beCarriable()) return remove(), false;
        remember(bag_);
        where_ = as;
        skin_.cover(bag_, true);
        return true;
    }

    void lookLike(const std::string& model) { skin_.choose(model); }

    hotbox::Bag look(Ped player) {
        find(player);
        if (!isThing()) skin_.remove();
        else skin_.cover(bag_, where_ != hotbox::Bag::InHand || !PED::IS_PED_IN_ANY_VEHICLE(player, FALSE, FALSE, FALSE));
        return where_;
    }

    // The game calls every such bag a grocery bag. While there is an order it carries the customer's name.
    static void nameAfter(const std::string& customer) {
        for (const uint32_t label : kGroceryBag) {
            const BOOL named = textLabelSet(label, (customer + "'s order").c_str());
            (void)named;
        }
    }
    static void nameAsUsual() {
        for (const uint32_t label : kGroceryBag) textLabelClear(label);
    }

    void giveToCourier(Ped courier) { handTo(courier, hotbox::Bag::InHand); }
    void giveToCustomer(Ped customer) { handTo(customer, hotbox::Bag::Given); }
    void giveToStaff(Ped staff) { handTo(staff, hotbox::Bag::Waiting); }

    // Leaves the bag in the world without us.
    void letGo() {
        if (isThing()) ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&bag_));
        skin_.letGo();
        forget();
    }

    void remove() {
        skin_.remove();
        if (isThing()) erase(bag_);
        forget();
    }

    // A reload of the plugins forgets the bag but leaves it in the world, so the process keeps its handle.
    static void removeForgotten() {
        BagSkin::removeForgotten();
        wchar_t kept[64] = {};
        Object bag;
        if (GetEnvironmentVariableW(kKept, kept, 64) && swscanf(kept, L"%llu %llu", &bag.a, &bag.b) == 2 && ENTITY::DOES_ENTITY_EXIST(bag)) erase(bag);
        SetEnvironmentVariableW(kKept, nullptr);
    }

private:
    static constexpr const char* kModel = "prop_am_con_bag_player_store_01a";
    static constexpr uint32_t kFromTrunk = 0x15fbf1ce;  // the model of a "Grocery Bag" that a trunk hands out
    static constexpr uint32_t kGroceryBag[] = {0xB9118460, 0xA44C3C22, 0xB1E8F755, 0xCA62D52B};  // the texts "Grocery Bag"
    static constexpr wchar_t kKept[] = L"LARPHOTBOX_BAG";
    static constexpr Hash kUnderTheArm = 390585735;  // how the game's own grocery bags are carried
    static constexpr Hash kLeftArm = static_cast<Hash>(-914080701);
    static constexpr float kArmsReach = 6;

    bool isThing() const { return bag_.valid() && ENTITY::DOES_ENTITY_EXIST(bag_); }

    void find(Ped player) {
        if (where_ == hotbox::Bag::Given) return;
        const Entity held = PED::_GET_FIRST_ENTITY_PED_IS_CARRYING(player);
        if (where_ != hotbox::Bag::Waiting) takeOver(held);
        if (isThing()) {
            if (held == bag_) where_ = hotbox::Bag::InHand;
            else if (where_ != hotbox::Bag::Waiting) where_ = hotbox::Bag::OnGround;
        } else if (where_ == hotbox::Bag::InHand && findCarBeside(player)) {
            where_ = hotbox::Bag::InTrunk;
        } else if (!isSomewhere()) {
            forget();
        }
    }

    void handTo(Ped person, hotbox::Bag as) {
        if (ENTITY::IS_ENTITY_ATTACHED(bag_)) PED::DETACH_CARRIABLE_ENTITY(bag_, FALSE, FALSE);
        TASK::TASK_CARRIABLE(bag_, kUnderTheArm, person, kLeftArm, 0);
        where_ = as;
    }

    bool beCarriable() {
        for (int i = 0; i < 40; i++, scriptWait(0)) {
            TASK::_REQUEST_CARRIABLE_CONFIG(kUnderTheArm, bag_);
            if (!TASK::_HAS_REQUESTED_CARRIABLE_CONFIG_LOADED(kUnderTheArm, bag_)) continue;
            TASK::TASK_CARRIABLE(bag_, kUnderTheArm, {}, 0, 0);
            return true;
        }
        return false;
    }

    void takeOver(Entity held) {
        if (isThing() || !held.valid() || !ENTITY::DOES_ENTITY_EXIST(held) || static_cast<uint32_t>(ENTITY::GET_ENTITY_MODEL(held)) != kFromTrunk) return;
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(held, TRUE, TRUE);
        bag_ = held;
        remember(bag_);
    }

    bool findCarBeside(Ped player) {
        const Vector3 here = ENTITY::GET_ENTITY_COORDS(player, TRUE);
        Entity nearest;
        if (worldGetNear(VH_WORLD_VEHICLES, &here, kArmsReach, &nearest, 1) < 1) return false;
        car_ = nearest;
        return true;
    }

    static void erase(Object& bag) {
        if (ENTITY::IS_ENTITY_ATTACHED(bag)) PED::DETACH_CARRIABLE_ENTITY(bag, FALSE, FALSE);
        ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&bag));
    }

    void forget() {
        bag_ = {};
        car_ = {};
        where_ = hotbox::Bag::Unknown;
        SetEnvironmentVariableW(kKept, nullptr);
    }

    static void remember(const Object& bag) {
        SetEnvironmentVariableW(kKept, (std::to_wstring(bag.a) + L" " + std::to_wstring(bag.b)).c_str());
    }

    BagSkin skin_;
    Object bag_;
    Entity car_;
    hotbox::Bag where_ = hotbox::Bag::Unknown;
};
