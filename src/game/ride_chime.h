// Plays the chime of a new request. It is a sound file beside the plugin, so the player can put another one in its place.
#pragma once
#include <windows.h>

#include <algorithm>
#include <filesystem>
#include <fstream>

#include "sdk/inc/main.h"
#include "../chime.h"

class RideChime {
public:
    RideChime(HMODULE module, float volume) : volume_(std::clamp(volume, 0.0f, 1.0f)) {
        wchar_t path[MAX_PATH] = {};
        GetModuleFileNameW(module, path, MAX_PATH);
        file_ = std::filesystem::path(path).replace_extension(L".wav");
        std::error_code unreadable;
        if (!std::filesystem::exists(file_, unreadable)) std::ofstream(file_, std::ios::binary) << chime::wav();
    }

    void begin() { timesLeft_ = kTimes; }

    void step() {
        if (timesLeft_ == 0 || (sound_ && audioPlaying(sound_) == 1)) return;
        timesLeft_--;
        sound_ = audioPlay(file_.c_str(), volume_, FALSE);
    }

    void stop() {
        timesLeft_ = 0;
        if (sound_) audioStop(sound_);
        sound_ = 0;
    }

private:
    static constexpr int kTimes = 5;

    std::filesystem::path file_;
    float volume_;
    int sound_ = 0, timesLeft_ = 0;
};
