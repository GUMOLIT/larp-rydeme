// The phone's own notifications, as a text message brings them: the white bubble slides in over the game with the phone's
// message tone, waits its turn behind others, and is gone when the player takes the phone out.
#pragma once
#include <string>

#include "sdk/inc/natives.h"
#include "../names.h"
#include "script_objects.h"

class Notifications {
public:
    explicit Notifications(uint64_t icon) : icon_(icon) {}

    // The card's id, or 0 when the game took none.
    uint32_t post(const std::string& title, const std::string& words, int milliseconds) {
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
            id, nobody, both(kNoApp, kTextMessage), both(0, titleLabel), wordsLabel, 0, 0, 0, icon_, 0,
            both(0, static_cast<uint32_t>(milliseconds)), 0, 0};
        static_assert(sizeof(cells) == 15 * 8);
        return scriptFunctionCall(kStory, kPost, cells, 15, nullptr, 0) ? id : 0;
    }

    bool isUp(uint32_t id) { return id && shownId() == id; }

    // Takes a card down that is still up.
    void withdraw(uint32_t id) {
        if (!isUp(id)) return;
        const uint64_t cells[] = {manager(), 1};
        scriptFunctionCall(kStory, kTakeDown, cells, 2, nullptr, 0);
    }

    // The player's own ringtone, as for a call, until the card that is up is gone. A phone on silent buzzes.
    void ring() {
        const uint64_t card = shown(), factory = script::value(manager() + kFactory);
        if (!card || !factory) return;
        const bool isSilent = script::value<int32_t>(script::value(factory + kSilence) + 8) > 0;
        const uint64_t cells[] = {card, isSilent ? kBuzz : ringtone(factory), script::value(factory + (isSilent ? kTones : kRingtones)), 1};
        if (cells[1]) scriptFunctionCall(kStory, kPlayTone, cells, 4, nullptr, 0);
    }

private:
    static constexpr uint32_t kStory = 0x17CA1D94, kLists = 0xE435BF6C, kShared = 0x08D17348;
    static constexpr uint32_t kServiceType = 3737, kManagerType = 3279;
    static constexpr uint32_t kPost = 0x2c8662, kTakeDown = 0x2c0b81, kEmptyList = 0xd554e, kPlayTone = 0x56e4b;
    static constexpr uint32_t kOwnerOf = 0x2d8471, kRingtoneOf = 0x41e2b2;  // of the lists of phones and of people
    static constexpr uint32_t kPhones = 0x48, kPeople = 0x50;               // where the maker of the cards has those lists
    static constexpr uint32_t kFactory = 8 + 0x18, kSilence = 8 + 0x60, kTones = 8 + 0x80, kRingtones = 8 + 0x88;
    static constexpr uint32_t kTextMessage = 2;
    static constexpr uint64_t kBuzz = static_cast<uint32_t>(-1241599931);
    static constexpr uint32_t kLabels = 16;
    static constexpr uint32_t kNoApp = names::joaat("Invalid");  // the scripts fail on an app that isn't theirs
    static constexpr Hash kSomeone = 1533292116;

    static constexpr uint64_t both(uint32_t low, uint32_t high) { return low | static_cast<uint64_t>(high) << 32; }

    uint64_t manager() {
        const uint64_t service = find();
        return service ? script::value(service + 8) : 0;
    }
    uint64_t shown() { return script::value(manager() + 0x58); }
    uint32_t shownId() {
        const uint64_t card = shown();
        return card ? script::value<uint32_t>(card + 8) : 0;
    }

    static uint64_t ringtone(uint64_t factory) {
        const script::StandIn phones(0x60, script::value(factory + 8 + kPhones)), people(0xb0, script::value(factory + 8 + kPeople));
        const uint64_t whose[] = {phones.at()};
        uint64_t owner = 0, tone = 0;
        if (!scriptFunctionCall(kShared, kOwnerOf, whose, 1, &owner, 1)) return 0;
        const uint64_t which[] = {people.at(), owner};
        return scriptFunctionCall(kShared, kRingtoneOf, which, 2, &tone, 1) ? static_cast<uint32_t>(tone) : 0;
    }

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
