// People say something in their own voice. The game has the lines, and picks one for the occasion.
#pragma once
#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"

namespace speech {

// What the staff of the game's own shops say.
inline constexpr uint32_t kWhatCanIGet = static_cast<uint32_t>(-1759311705), kSure = 250820389, kHereYouGo = 950031295;
// What the people on the street say.
inline constexpr uint32_t kHello = static_cast<uint32_t>(-1677574454), kThanks = 1769689615, kAnnoyed = static_cast<uint32_t>(-1424667722);

inline void say(Ped who, Ped to, uint32_t occasion) {
    constexpr uint32_t kShared = 0x08D17348, kSay = 0x506934;
    if (!who.valid() || !ENTITY::DOES_ENTITY_EXIST(who) || AUDIO::IS_ANY_SPEECH_PLAYING(who)) return;
    const uint64_t cells[] = {who.a, who.b, occasion, to.a, to.b};
    scriptFunctionCall(kShared, kSay, cells, 5, nullptr, 0);
}

}  // namespace speech
