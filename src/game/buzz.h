// What the phone tells the player while it is in the pocket.
#pragma once
#include <windows.h>

#include <string>

#include "sdk/inc/main.h"

class Buzz {
public:
    Buzz(HMODULE module, bool sound, float volume) : sound_(sound), volume_(volume) {
        wchar_t path[MAX_PATH] = {};
        GetModuleFileNameW(module, path, MAX_PATH);
        folder_ = path;
        folder_.resize(folder_.find_last_of(L'\\') + 1);
        // Newer than the ViceHook this is built for, so it is looked up.
        const HMODULE hook = GetModuleHandleW(L"ViceHook.dll");
        card_ = find<Card>(hook, "hudTextCard");
        clearCard_ = find<ClearCard>(hook, "hudTextCardClear");
        badge_ = find<Badge>(hook, "phoneAppBadge");
    }

    void order(const std::string& words, float seconds) {
        clear();
        play(L"LarpDasher.wav");
        if (card_) shown_ = card_("Dasher", words.c_str(), 0, seconds, 0);
        if (shown_) return;
        shown_ = hudNotice(VH_NOTICE_TOAST, ("Dasher: " + words).c_str(), seconds);
        notice_ = shown_ != 0;
    }

    void say(const std::string& words, float seconds = 5) { hudNotice(VH_NOTICE_TOAST, ("Dasher: " + words).c_str(), seconds); }

    void clear() {
        if (shown_ && notice_) hudNoticeClear(VH_NOTICE_TOAST, shown_);
        else if (shown_ && clearCard_) clearCard_(shown_);
        shown_ = 0, notice_ = false;
    }

    void badge(uint32_t app, bool on) const {
        if (badge_) badge_(app, on);
    }

private:
    using Card = int (*)(const char*, const char*, uint64_t, float, int);
    using ClearCard = void (*)(int);
    using Badge = BOOL (*)(uint32_t, BOOL);

    template <typename F>
    static F find(HMODULE module, const char* name) {
        return module ? reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(module, name))) : nullptr;
    }

    void play(const wchar_t* file) const {
        if (sound_) audioPlay((folder_ + file).c_str(), volume_, FALSE);
    }

    bool sound_, notice_ = false;
    float volume_;
    int shown_ = 0;
    std::wstring folder_;
    Card card_ = nullptr;
    ClearCard clearCard_ = nullptr;
    Badge badge_ = nullptr;
};
