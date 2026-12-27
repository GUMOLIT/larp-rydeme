// The phone's own notifications, posted as the game's taxi app posts its own: the card slides in over the game, waits its
// turn behind others, and is gone when the player takes the phone out.
#pragma once
#include <string>

#include "sdk/inc/natives.h"
#include "../names.h"
#include "script_objects.h"

class Notifications {
public:
    enum Card : uint32_t { Small = 0, Whole = 1 };

    explicit Notifications(uint64_t icon) : icon_(icon) {}

    // The card's id, or 0 when the game took none.
    uint32_t post(const std::string& title, const std::string& words, int milliseconds, Card card = Small) {
        const uint64_t service = find();
        uint64_t nobody = 0;
        if (!service || !scriptFunctionCall(kLists, kEmptyList, nullptr, 0, &nobody, 1)) return 0;
        const uint32_t turn = next_++ % kLabels, id = names::joaat("larphotbox_notification") + next_;
        const uint32_t titleLabel = names::joaat("larphotbox_title"), wordsLabel = names::joaat("larphotbox_words") + turn;
        textLabelSet(titleLabel, title.c_str());
        textLabelSet(wordsLabel, words.c_str());
        Hash player = PLAYER::VI_GET_PLAYER_CHARACTER_HASH(PLAYER::GET_PLAYER_INDEX());
        if (!player) player = kSomeone;
        const uint64_t cells[] = {
            service, player,
            id, nobody, both(kNoApp, card), both(card == Whole, titleLabel), wordsLabel, 0, 0, 0, icon_, 0,
            both(0, static_cast<uint32_t>(milliseconds)), 0, 0};
        static_assert(sizeof(cells) == 15 * 8);
        return scriptFunctionCall(kStory, kPost, cells, 15, nullptr, 0) ? id : 0;
    }

    // Takes a card down that is still up.
    void withdraw(uint32_t id) {
        const uint64_t service = id ? find() : 0;
        if (!service) return;
        const uint64_t manager = script::value(service + 8), shown = script::value(manager + 0x58);
        if (!shown || script::value<uint32_t>(shown + 8) != id) return;
        const uint64_t cells[] = {manager, 1};
        scriptFunctionCall(kStory, kTakeDown, cells, 2, nullptr, 0);
    }

private:
    static constexpr uint32_t kStory = 0x17CA1D94, kLists = 0xE435BF6C;
    static constexpr uint32_t kServiceType = 3737, kManagerType = 3279;
    static constexpr uint32_t kPost = 0x2c8662, kTakeDown = 0x2c0b81, kEmptyList = 0xd554e;
    static constexpr uint32_t kLabels = 16;
    static constexpr uint32_t kNoApp = names::joaat("Invalid");  // the scripts fail on an app that isn't theirs
    static constexpr Hash kSomeone = 1533292116;

    static constexpr uint64_t both(uint32_t low, uint32_t high) { return low | static_cast<uint64_t>(high) << 32; }

    // The scripts move their objects about, so the one found last is looked at again before each use.
    uint64_t find() {
        const uint64_t service = script::type(kStory, kServiceType), manager = script::type(kStory, kManagerType);
        const auto whole = [&](uint64_t object) { return script::isA(object, service) && script::isA(script::value(object + 8), manager); };
        if (!service || !whole(service_)) service_ = script::find(service, whole);
        return service_;
    }

    uint64_t icon_, service_ = 0;
    uint32_t next_ = 0;
};
