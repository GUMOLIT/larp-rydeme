// Overhears the messages the phone's own script is given. It only copies them: taking one would keep it from the game.
#pragma once
#include <windows.h>

#include <cstring>
#include <vector>

#include "sdk/inc/main.h"
#include "../phone_events.h"

namespace phone_watch {

inline SRWLOCK lock = SRWLOCK_INIT;
inline std::vector<phone::Message> heard;

inline void onPeek(uint64_t, const uint64_t* args, int argc, const uint64_t* ret) {
    if (argc < 2 || !ret || !(ret[0] & 0xFF) || static_cast<uint32_t>(args[0]) != phone::kCellphone || !args[1]) return;
    uint64_t cell[2];
    std::memcpy(cell, reinterpret_cast<const void*>(args[1]), sizeof(cell));
    AcquireSRWLockExclusive(&lock);
    if (heard.size() < 64) heard.push_back({static_cast<uint32_t>(cell[0]), static_cast<uint32_t>(cell[1])});
    ReleaseSRWLockExclusive(&lock);
}

inline bool begin() { return nativeWatch(0x0D8086C86FDC8EFCull, &onPeek); }  // EVENTS_UI_PEEK_MESSAGE

inline std::vector<phone::Message> take() {
    std::vector<phone::Message> out;
    AcquireSRWLockExclusive(&lock);
    out.swap(heard);
    ReleaseSRWLockExclusive(&lock);
    return out;
}

}  // namespace phone_watch
