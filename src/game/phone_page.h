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
    const uint64_t cells[] = {phone.at(), names::joaat("to_app_hotbox")};
    uint64_t went = 0;
    return scriptFunctionCall(kStory, kFollowLink, cells, 2, &went, 1) && (went & 0xFF);
}

// As when the player chooses the camera's tile. FALSE while the phone is away.
inline bool openCamera() {
    constexpr uint32_t kHomeScreen = 1161, kChooseTile = 0x1d6fd1, kActive = 8;
    const uint64_t home = script::find(script::type(kStory, kHomeScreen), [](uint64_t object) { return script::value<uint8_t>(object + kActive) == 1; });
    const uint64_t cells[] = {home, names::joaat("item_selected"), names::joaat("camera")};
    return home && scriptFunctionCall(kStory, kChooseTile, cells, 3, nullptr, 0);
}

}  // namespace phone_page
