// A line among those the game shows for the person the player has in focus, as "Greet" is, with a button of its own.
#pragma once
#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"
#include "../names.h"

namespace focus {

inline bool isOn(Ped person) {
    const int me = PLAYER::GET_PLAYER_INDEX();
    Entity target;
    return person.valid() && PLAYER::_IS_PLAYER_FREE_FOCUSING(me) &&
           PLAYER::GET_PLAYER_INTERACTION_TARGET_ENTITY(me, reinterpret_cast<Any>(&target), FALSE, FALSE) && target == person;
}

}  // namespace focus

class Prompt {
public:
    // The game has "Order" of a shop and "Taunt" for people on the street on one of these each, so ours takes the other.
    static constexpr Hash kForStaff = names::joaat("INPUT_CONTEXT_X"), kForPeople = static_cast<Hash>(-17122892);

    Prompt(const char* name, const char* words, Hash button) : label_(names::joaat(name)), button_(button) { textLabelSet(label_, words); }
    ~Prompt() { hide(); }

    // Shows the line while WANTED and PERSON is in focus. TRUE in the moment the player presses its button.
    bool offer(Ped person, bool wanted) {
        if (!wanted || !focus::isOn(person)) return hide(), false;
        if (!shown()) show();
        PAD::DISABLE_CONTROL_ACTION(0, kEnterVehicle, TRUE);  // shares a button with us, and beside a car it would win
        return HUD::_UI_PROMPT_IS_JUST_PRESSED(handle_);
    }

    void hide() {
        if (shown()) HUD::_UI_PROMPT_DELETE(handle_);
        handle_ = 0;
    }

private:
    static constexpr Hash kEnterVehicle = static_cast<Hash>(-822242784);

    bool shown() const { return handle_ && HUD::_UI_PROMPT_IS_VALID(handle_); }
    void show() {
        constexpr int kPriority = 3, kOnFoot = 1;
        handle_ = HUD::_UI_PROMPT_REGISTER_BEGIN();
        HUD::_UI_PROMPT_SET_CONTROL_ACTION(handle_, button_);
        _UNNAMED::_0x62CFE87AB90C8339(handle_, static_cast<int>(label_));  // its text
        HUD::_UI_PROMPT_SET_PRIORITY(handle_, kPriority);
        HUD::_UI_PROMPT_SET_TRANSPORT_MODE(handle_, kOnFoot);
        HUD::_UI_PROMPT_SET_STANDARD_MODE(handle_, 0);
        HUD::_UI_PROMPT_REGISTER_END(handle_);
    }

    uint32_t label_;
    Hash button_;
    int handle_ = 0;
};
