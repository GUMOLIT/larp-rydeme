// Opens pages of the phone the way the game does.
#pragma once
#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"
#include "../names.h"
#include "script_objects.h"

namespace phone_page {

inline constexpr uint32_t kStory = 0x17CA1D94;

// As when the player answers a notification. FALSE while the phone isn't on its home screen yet.
inline bool openOurs() {
    constexpr uint32_t kFollowLink = 0xc009d;
    const uint64_t flow = vh::invoke<uint64_t>(0x89ED4E3CEB6ADDBDull, names::joaat("cellphone"));
    if (!flow) return false;
    const script::StandIn phone(8, flow);
    const uint64_t cells[] = {phone.at(), names::joaat("to_app_rydeme")};
    uint64_t went = 0;
    return scriptFunctionCall(kStory, kFollowLink, cells, 2, &went, 1) && (went & 0xFF);
}

}  // namespace phone_page
