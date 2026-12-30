// Which page is up, which button a press means, and when the focus goes to the first button.
#pragma once
#include <optional>

#include "phone_events.h"
#include "view.h"

namespace rydeme {

class Screen {
public:
    static constexpr double kSplashSeconds = 0.9;
    static constexpr double kGuardSeconds = 0.5;  // a page that came by itself takes no press this long

    void opened(double now) { splashUntil_ = now + kSplashSeconds; }
    bool splash(double now) const { return now < splashUntil_; }

    // The page to show now. Call it after the rules moved on.
    const View& paint(const Driver& driver, const World& world, const Surroundings& around, double now) {
        view_ = rydeme::paint(driver, world, around);
        if (splash(now)) view_.page = pages::Shown::Splash, view_.buttons.clear(), view_.on(pages::Switch::Map) = false;
        const bool choosing = view_.page == pages::Shown::ChooseProduct;  // its cards are pressed themselves
        view_.on(pages::Switch::Choices) = choosing;
        view_.on(pages::Switch::Drawer) = !choosing && !view_.buttons.empty();
        for (int i = 0; i < pages::kButtons; i++) paintButton(i);
        if (view_.page != page_) {
            page_ = view_.page;
            changedAt_ = now;
            if (!byPress_) guardUntil_ = now + kGuardSeconds;
        }
        byPress_ = false;
        return view_;
    }

    // What the press asks the rules to do, if anything.
    std::optional<Action> meaning(phone::Press press, double now) {
        if (press == phone::Press::Opened) return opened(now), std::nullopt;
        if (splash(now)) return std::nullopt;
        std::optional<Action> action;
        if (press == phone::Press::Back) {
            if (view_.on(pages::Switch::BackInside)) action = Action::Back;
        } else if (const size_t which = static_cast<size_t>(press) - static_cast<size_t>(phone::Press::Button0); which < view_.buttons.size() && now >= guardUntil_) {
            action = view_.buttons[which].action;
        }
        byPress_ = action.has_value();
        return action;
    }

    // The focus index goes to 1 and back to 0 after a page change: only a change of it moves the focus.
    int focus(double now) const { return now - changedAt_ >= 0.05 && now - changedAt_ < 0.15 ? 1 : 0; }

    const View& view() const { return view_; }

private:
    void paintButton(int i) {
        constexpr pages::Text kLabels[] = {pages::Text::Button0, pages::Text::Button1, pages::Text::Button2, pages::Text::Button3};
        constexpr pages::Switch kShown[] = {pages::Switch::Button0Shown, pages::Switch::Button1Shown, pages::Switch::Button2Shown, pages::Switch::Button3Shown};
        constexpr pages::Switch kPink[] = {pages::Switch::Button0Pink, pages::Switch::Button1Pink, pages::Switch::Button2Pink, pages::Switch::Button3Pink};
        const bool shown = view_.on(pages::Switch::Drawer) && static_cast<size_t>(i) < view_.buttons.size();
        view_.on(kShown[i]) = shown;
        view_.on(kPink[i]) = shown && view_.buttons[static_cast<size_t>(i)].isPink;
        if (shown) view_.text(kLabels[i]) = view_.buttons[static_cast<size_t>(i)].label;
    }

    View view_;
    pages::Shown page_ = pages::Shown::Splash;
    double splashUntil_ = -1, changedAt_ = -1, guardUntil_ = -1;
    bool byPress_ = false;
};

}  // namespace rydeme
