// What reaches the player outside the app: the phone's own notifications, and the line that says what to do next.
#pragma once
#include <windows.h>

#include <string>

#include "sdk/inc/main.h"
#include "../notice.h"
#include "notification.h"

class Buzz {
public:
    explicit Buzz(uint64_t icon) : cards_(icon) {
        // Newer than the ViceHook this is built for, so it is looked up.
        const HMODULE hook = GetModuleHandleW(L"ViceHook.dll");
        badge_ = hook ? reinterpret_cast<Badge>(reinterpret_cast<void*>(GetProcAddress(hook, "phoneAppBadge"))) : nullptr;
    }

    void order(const std::string& words, double now) {
        clear();
        desk_.put({words, 15000, true}, now);
    }

    void say(const std::string& words, double now) { desk_.put({words, 6000, false}, now); }

    void step(double now, bool holdsPhone) {
        const auto notice = desk_.take(now, holdsPhone);
        if (!notice) return;
        const uint32_t card = cards_.post(kSender, notice->words, notice->milliseconds, notice->isOrder ? Notifications::Whole : Notifications::Small);
        if (notice->isOrder) order_ = card;
    }

    // Takes the card of an order down.
    void clear() {
        desk_.dropOrder();
        cards_.withdraw(order_);
        order_ = 0;
    }

    void badge(uint32_t app, bool on) const {
        if (badge_) badge_(app, on);
    }

    void objective(const std::string& words) {
        if (words == objective_) return;
        objective_ = words;
        const BOOL shown = words.empty() ? hudObjectiveClear() : hudObjective(words.c_str(), kObjectiveMs);
        (void)shown;  // FALSE while a mission shows a line of its own, which comes first
    }

private:
    using Badge = BOOL (*)(uint32_t, BOOL);
    static constexpr const char* kSender = "Hotbox";
    static constexpr int kObjectiveMs = 9000;

    hotbox::NoticeDesk desk_;
    Notifications cards_;
    uint32_t order_ = 0;
    std::string objective_;
    Badge badge_ = nullptr;
};
