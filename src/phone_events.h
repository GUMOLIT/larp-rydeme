// What the phone's script is told about our tile and our buttons.
#pragma once
#include <cstdint>
#include <vector>

#include "names.h"

namespace phone {

inline constexpr uint32_t kAppId = names::joaat("larphotbox");
inline constexpr uint32_t kCellphone = names::joaat("cellphone");
inline constexpr uint32_t kItemFocused = names::joaat("item_focused"), kItemSelected = names::joaat("item_selected");
inline constexpr uint32_t kTempExitScreen = names::joaat("temp_exit_screen");
inline constexpr uint32_t kLaunchFocusedApp = 0xE15DE0A1;
inline constexpr uint32_t kBackParameter = names::joaat("larphotbox_back");
inline constexpr uint32_t kButtonParameters[] = {names::joaat("larphotbox_button_0"), names::joaat("larphotbox_button_1"),
                                                 names::joaat("larphotbox_button_2")};

struct Message {
    uint32_t event = 0, parameter = 0;
};

enum class Press { Opened, Button0, Button1, Button2, Back };

class Listener {
public:
    bool tileFocused() const { return tileFocused_; }
    bool open() const { return open_; }
    // The home screen is up, and one of its tiles has the focus.
    bool atHome() const { return atHome_; }
    // Another app was opened over ours.
    void leave() { open_ = false; }

    void hear(Message m, double now) {
        if (m.event == kItemFocused) return focus(m.parameter);
        if (m.event != kItemSelected) return;
        if (m.parameter == kTempExitScreen) {
            tileFocused_ = open_ = atHome_ = false;
        } else if (m.parameter == kLaunchFocusedApp) {
            atHome_ = false;
            if (!tileFocused_) return;
            tileFocused_ = false;
            open_ = true;
            presses_.push_back(Press::Opened);
        } else if (const int which = pressed(m.parameter); which >= 0 && !(m.parameter == last_ && now - lastAt_ < kSamePress)) {
            open_ = true;  // it says so itself, whatever was missed before
            presses_.push_back(static_cast<Press>(which));
        }
        last_ = m.parameter, lastAt_ = now;
    }

    std::vector<Press> takePresses() {
        std::vector<Press> out;
        out.swap(presses_);
        return out;
    }

private:
    static constexpr double kSamePress = 0.12;  // more than one script may look at the same message

    void focus(uint32_t item) {
        tileFocused_ = item == kAppId;
        open_ = pressed(item) >= 0;
        atHome_ = !open_;
    }
    static int pressed(uint32_t parameter) {
        for (int i = 0; i < 3; i++)
            if (parameter == kButtonParameters[i]) return static_cast<int>(Press::Button0) + i;
        return parameter == kBackParameter ? static_cast<int>(Press::Back) : -1;
    }

    bool tileFocused_ = false, open_ = false, atHome_ = false;
    uint32_t last_ = 0;
    double lastAt_ = -1;
    std::vector<Press> presses_;
};

}  // namespace phone
