// What reaches the player outside the app: the phone's own notifications, and the line that says what to do next.
#pragma once
#include <windows.h>

#include <string>
#include <utility>

#include "sdk/inc/main.h"
#include "../notice.h"
#include "notification.h"
#include "ride_chime.h"
#include "phone_page.h"

class Buzz {
public:
    Buzz(uint64_t icon, RideChime chime) : cards_(icon), chime_(std::move(chime)) {
        // Newer than the ViceHook this is built for, so it is looked up.
        const HMODULE hook = GetModuleHandleW(L"ViceHook.dll");
        badge_ = hook ? reinterpret_cast<Badge>(reinterpret_cast<void*>(GetProcAddress(hook, "phoneAppBadge"))) : nullptr;
    }

    void request(const std::string& words, double now) {
        clear();
        desk_.put({words, 15000, true}, now);
    }

    void say(const std::string& words, double now) { desk_.put({words, 6000, false}, now); }

    // An answer to a button of the app: the game shows no notification while the phone is in the hand.
    static void hint(const std::string& words) { hudSubtitle(words.c_str(), kHintMs); }

    void step(double now, bool holdsPhone) {
        chimeForRequest(now);
        if (const auto notice = desk_.take(now, holdsPhone)) {
            card_ = cards_.post(kSender, notice->words, notice->milliseconds);
            if (notice->isRequest) request_ = card_, chimesAt_ = 0;
        }
        if (desk_.isAnswer(now, holdsPhone, card_ && !holdsPhone && cards_.isUp(card_)) && phone_page::openOurs()) desk_.answered();
    }

    // Takes the card of a request down.
    void clear() {
        desk_.dropRequest();
        cards_.withdraw(request_);
        request_ = 0;
        chime_.stop();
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
    // The card starts with the tone of a message, so the chime waits for its end. A phone on silent buzzes.
    void chimeForRequest(double now) {
        constexpr double kToneSeconds = 0.9, kBegan = -1;
        if (!request_ || !cards_.isUp(request_)) return chime_.stop();
        if (chimesAt_ == kBegan) return chime_.step();
        if (chimesAt_ == 0) chimesAt_ = now + kToneSeconds;
        if (now < chimesAt_) return;
        chimesAt_ = kBegan;
        if (cards_.isSilent()) cards_.vibrate();
        else chime_.begin();
    }

    using Badge = BOOL (*)(uint32_t, BOOL);
    static constexpr const char* kSender = "RydeMe";
    static constexpr int kObjectiveMs = 9000, kHintMs = 3500;

    rydeme::NoticeDesk desk_;
    Notifications cards_;
    RideChime chime_;
    uint32_t card_ = 0, request_ = 0;
    double chimesAt_ = 0;
    std::string objective_;
    Badge badge_ = nullptr;
};
