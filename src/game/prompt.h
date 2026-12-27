// A line at the bottom right with the button for it, as the game shows for what the player can do here.
#pragma once
#include "sdk/inc/main.h"
#include "sdk/inc/natives.h"

class Prompt {
public:
    Prompt(const char* name, const char* words) : label_(names::joaat(name)) { textLabelSet(label_, words); }
    ~Prompt() { hide(); }

    // Shows the line while WANTED. TRUE in the moment the player presses its button.
    bool offer(bool wanted) {
        if (!wanted) return hide(), false;
        if (!shown()) show();
        PAD::DISABLE_CONTROL_ACTION(0, kEnterVehicle, TRUE);  // the same button, and beside a car it would win
        // A door with a lock to pick has a line for this button too, and may take the press from ours.
        return HUD::_UI_PROMPT_IS_JUST_PRESSED(handle_) || PAD::IS_CONTROL_JUST_PRESSED(0, kInteract);
    }

private:
    static constexpr Hash kInteract = static_cast<Hash>(-17122892);  // the button that picks things up

    static constexpr Hash kEnterVehicle = static_cast<Hash>(-822242784);

    bool shown() const { return handle_ && HUD::_UI_PROMPT_IS_VALID(handle_); }
    void show() {
        constexpr int kPriority = 3, kOnFoot = 1;
        handle_ = HUD::_UI_PROMPT_REGISTER_BEGIN();
        HUD::_UI_PROMPT_SET_CONTROL_ACTION(handle_, kInteract);
        _UNNAMED::_0x62CFE87AB90C8339(handle_, static_cast<int>(label_));  // its text
        HUD::_UI_PROMPT_SET_PRIORITY(handle_, kPriority);
        HUD::_UI_PROMPT_SET_TRANSPORT_MODE(handle_, kOnFoot);
        HUD::_UI_PROMPT_SET_STANDARD_MODE(handle_, 0);
        HUD::_UI_PROMPT_REGISTER_END(handle_);
    }
    void hide() {
        if (shown()) HUD::_UI_PROMPT_DELETE(handle_);
        handle_ = 0;
    }

    uint32_t label_;
    int handle_ = 0;
};
