// Hands the game our layouts at the moment it reads its own. The launcher, the home screen and the app's flow are
// read once per game start, in any order, the app's screen each time the app opens. Works only on the build whose code is as expected.
#pragma once
#include <windows.h>

#include <atomic>
#include <vector>

#include "build/pages_data.h"
#include "sdk/inc/main.h"
#include "../phone_edit.h"
#include "../stream_name.h"

namespace layout_hook {

inline constexpr uintptr_t kOpen = 0x48c90;
inline constexpr uint8_t kOpenStarts[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x30, 0x01, 0x00, 0x00};
using Open = void* (*)(void* manager, const char* name, const char* mode, bool flag);

inline Open original = nullptr;
inline std::atomic<const char*> launcherProblem{nullptr}, homeProblem{nullptr};
inline std::atomic<bool> launcherDone{false}, homeDone{false};

// The launcher is not read again after a reload of the plugins, so the process remembers that it is ours.
inline constexpr wchar_t kOurs[] = L"LARPHOTBOX_IN_LAUNCHER";
inline bool launcherIsOurs() { return GetEnvironmentVariableW(kOurs, nullptr, 0) > 0; }

// What the game still reads must stay where it is, so the last few buffers are kept.
class Buffers {
public:
    const std::vector<uint8_t>& keep(std::vector<uint8_t> bytes) {
        AcquireSRWLockExclusive(&lock_);
        std::vector<uint8_t>& place = kept_[next_++ % kCount];
        place.swap(bytes);
        ReleaseSRWLockExclusive(&lock_);
        return place;
    }

private:
    static constexpr size_t kCount = 16;
    SRWLOCK lock_ = SRWLOCK_INIT;
    std::vector<uint8_t> kept_[kCount];
    size_t next_ = 0;
};
inline Buffers buffers;

inline bool edited(const MemoryName& file, const char* (*edit)(layout::Tokens&), std::atomic<const char*>& problem, MemoryName& out) {
    layout::Tokens tokens;
    if (!layout::read(file.bytes, file.size, tokens)) return problem = "it can't be read", false;
    if (const char* why = edit(tokens)) return problem = why, false;
    const std::vector<uint8_t>& bytes = buffers.keep(layout::write(tokens));
    out = {bytes.data(), bytes.size(), file.rest};
    return true;
}

inline bool replacement(const MemoryName& file, MemoryName& out) {
    switch (phone_edit::recognise(file.bytes, file.size)) {
        case phone_edit::File::Launcher:
            if (!edited(file, phone_edit::editLauncher, launcherProblem, out)) return false;
            SetEnvironmentVariableW(kOurs, L"1");
            return launcherDone = true;
        case phone_edit::File::Home:
            // Read before the launcher or after it. With a launcher that isn't ours, the tile's link would lead nowhere.
            if (launcherProblem || !edited(file, phone_edit::editHome, homeProblem, out)) return false;
            return homeDone = true;
        case phone_edit::File::Flow:
            // Kept by the game from the first read on, which may come before the launcher's. Only our tile leads to it.
            out = {pages::kFlow, sizeof(pages::kFlow), file.rest};
            return !launcherProblem;
        case phone_edit::File::Screen:
            out = {pages::kScreen, sizeof(pages::kScreen), file.rest};
            return !launcherProblem;
        case phone_edit::File::Other: break;
    }
    return false;
}

inline void* open(void* manager, const char* name, const char* mode, bool flag) {
    MemoryName file, ours;
    if (MemoryName::parse(name, file) && replacement(file, ours)) return original(manager, ours.text().c_str(), mode, flag);
    return original(manager, name, mode, flag);
}

inline bool install(HMODULE module) {
    size_t size = 0;
    auto* image = static_cast<uint8_t*>(getGameImage(&size));
    if (!image || size < kOpen + sizeof(kOpenStarts)) return false;
    return hookInstall(module, image + kOpen, reinterpret_cast<void*>(&open), reinterpret_cast<void**>(&original), kOpenStarts, sizeof(kOpenStarts)) > 0;
}

}  // namespace layout_hook
