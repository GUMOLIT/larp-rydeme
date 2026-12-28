// The look of an order's bag. The game stows only its own grocery bag, so that is what is carried, and the bag of the
// restaurant is worn over it. The game offers no pickup for an invisible bag, so that bag is made transparent instead.
#pragma once
#include <windows.h>

#include <string>

#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"
#include "../names.h"

class BagSkin {
public:
    // Before the bag comes into the world.
    void choose(const std::string& model) { model_ = names::name64(model), isRefused_ = false; }

    // Every frame, as the game shows its bag again when someone steps out of a car.
    void cover(Entity bag, bool isSeen) {
        if (!model_ || isRefused_) return;
        if (!isThing() || on_ != bag) isRefused_ = !putOver(bag);
        if (isRefused_) return;
        if (ENTITY::GET_ENTITY_ALPHA(bag) != 0) ENTITY::SET_ENTITY_ALPHA(bag, 0, FALSE);
        if (ENTITY::IS_ENTITY_VISIBLE(skin_) != isSeen) ENTITY::SET_ENTITY_VISIBLE(skin_, isSeen);
    }

    void remove() {
        if (isThing()) ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&skin_));
        forget();
    }

    // Stays on a bag that is left in the world.
    void letGo() {
        if (isThing()) ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&skin_));
        forget();
    }

    static void removeForgotten() {
        wchar_t kept[64] = {};
        Object skin;
        if (GetEnvironmentVariableW(kKept, kept, 64) && swscanf(kept, L"%llu %llu", &skin.a, &skin.b) == 2 && ENTITY::DOES_ENTITY_EXIST(skin)) ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&skin));
        SetEnvironmentVariableW(kKept, nullptr);
    }

private:
    static constexpr wchar_t kKept[] = L"LARPHOTBOX_SKIN";

    bool isThing() const { return skin_.valid() && ENTITY::DOES_ENTITY_EXIST(skin_); }

    bool putOver(Entity bag) {
        remove();
        if (!spawnObject(model_, ENTITY::GET_ENTITY_COORDS(bag, TRUE), &skin_)) return forget(), false;
        ENTITY::SET_ENTITY_COLLISION(skin_, FALSE, FALSE, FALSE);
        ENTITY::ATTACH_ENTITY_TO_ENTITY(skin_, bag, 0, {}, {}, FALSE, FALSE, FALSE, FALSE, 2);
        SetEnvironmentVariableW(kKept, (std::to_wstring(skin_.a) + L" " + std::to_wstring(skin_.b)).c_str());
        on_ = bag;
        return true;
    }

    void forget() {
        skin_ = {}, on_ = {};
        SetEnvironmentVariableW(kKept, nullptr);
    }

    uint64_t model_ = 0;
    Object skin_;
    Entity on_;
    bool isRefused_ = false;
};
