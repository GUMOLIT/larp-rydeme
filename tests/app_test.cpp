#include "../src/names.h"
#include "../src/phone_events.h"
#include "../src/rules/jolt.h"
#include "../src/screen.h"
#include "../src/notice.h"
#include "check.h"

using namespace rydeme;
using phone::Listener, phone::Press;

TEST("a held phone keeps only the last notice, and not for long") {
    rydeme::NoticeDesk desk;
    desk.put({"You missed an order.", 6000, false}, 1);
    desk.put({"New order", 15000, true}, 2);
    CHECK(!desk.take(3, true));
    CHECK(desk.take(40, false)->words == "New order" && !desk.take(41, false));
    desk.put({"New order", 15000, true}, 50);
    desk.dropRequest();
    CHECK(!desk.take(51, false));
    desk.put({"Take a photo first.", 6000, false}, 60);
    desk.dropRequest();
    CHECK(!desk.take(85, true) && !desk.take(86, false));
}

TEST("the phone taken out at a notice opens the app, and at any other time it doesn't") {
    rydeme::NoticeDesk desk;
    CHECK(!desk.isAnswer(1, false, true) && desk.isAnswer(1.1, true, false) && desk.isAnswer(3, true, false));
    desk.answered();
    CHECK(!desk.isAnswer(3.1, true, false) && !desk.isAnswer(4, false, false));
    CHECK(!desk.isAnswer(5, true, false) && !desk.isAnswer(6, false, false));
    CHECK(!desk.isAnswer(7, false, true) && !desk.isAnswer(8, true, false));
    CHECK(!desk.isAnswer(9, false, true) && desk.isAnswer(9.1, true, false) && !desk.isAnswer(14, true, false));
}

TEST("names hash as the game hashes them") {
    static_assert(names::joaat("examplephoneapp") == names::joaat("ExamplePhoneApp"));
    CHECK(names::name64("player_story000_00") == 0x6B13B6B43F959856ull);
    CHECK(names::name64("prop_am_gurney_01a") == 0x69A90EE1885248A2ull);
    CHECK(names::name64("APP_ICON_DEFAULT") == 0x7F76BAFA77B67264ull && names::name64("app_icon_camera") == 0xC25D6A6B7CA1E49Full);
    CHECK(names::boneTag("SKEL_HEAD") == 0x5226 && names::boneTag("skel_r_forearm") == 0xD3AB && names::boneTag("SKEL_PELVIS") == 0xDB88);
}

TEST("the app opens only from its own tile") {
    Listener phone;
    phone.hear({phone::kItemSelected, phone::kLaunchFocusedApp}, 1);
    CHECK(!phone.open() && phone.takePresses().empty());
    phone.hear({phone::kItemFocused, phone::kAppId}, 2);
    CHECK(phone.tileFocused());
    phone.hear({phone::kItemSelected, phone::kLaunchFocusedApp}, 3);
    CHECK(phone.open() && !phone.tileFocused() && phone.takePresses() == std::vector<Press>{Press::Opened});
    phone.hear({phone::kItemSelected, phone::kTempExitScreen}, 4);
    CHECK(!phone.open());
}

TEST("a button seen twice at once is one press, and two presses are two") {
    Listener phone;
    phone.hear({phone::kItemSelected, phone::kButtonParameters[1]}, 1);
    phone.hear({phone::kItemSelected, phone::kButtonParameters[1]}, 1.02);
    phone.hear({phone::kItemSelected, phone::kButtonParameters[1]}, 1.5);
    phone.hear({phone::kItemSelected, phone::kBackParameter}, 1.55);
    CHECK((phone.takePresses() == std::vector<Press>{Press::Button1, Press::Button1, Press::Back}));
}

TEST("leaving for the home screen closes the app") {
    Listener phone;
    phone.hear({phone::kItemFocused, phone::kButtonParameters[0]}, 1);
    CHECK(phone.open());
    phone.hear({phone::kItemFocused, phone::kAppId}, 2);
    CHECK(!phone.open() && phone.tileFocused());
}

TEST("the splash takes no presses, then the first page does") {
    Driver driver(3);
    World world;
    world.player = {-1626, -497, 4};
    Screen screen;
    screen.meaning(Press::Opened, 10);
    CHECK(screen.paint(driver, world, {}, 10).page == pages::Shown::Splash && screen.view().buttons.empty());
    CHECK(!screen.meaning(Press::Button0, 10.2));
    CHECK(screen.paint(driver, world, {}, 11).page == pages::Shown::Home);
    CHECK(!screen.meaning(Press::Button0, 11.1));
    CHECK(screen.meaning(Press::Button0, 12) == Action::GoOnline);
    driver.press(Action::GoOnline, world), screen.paint(driver, world, {}, 12.01);
    CHECK(screen.meaning(Press::Button0, 12.1) == Action::Standard);
}

TEST("the cars to choose from take the place of the buttons") {
    Driver driver(3);
    World world;
    world.player = {-1626, -497, 4};
    Screen screen;
    using pages::Switch;
    const auto on = [&](Switch which) { return screen.view().on(which); };
    screen.paint(driver, world, {}, 1);
    CHECK(on(Switch::Drawer) && !on(Switch::Choices) && on(Switch::Button0Shown));
    driver.press(Action::GoOnline, world);
    CHECK(screen.paint(driver, world, {}, 2).page == pages::Shown::ChooseProduct);
    CHECK(!on(Switch::Drawer) && on(Switch::Choices) && !on(Switch::Button0Shown));
    CHECK(screen.meaning(Press::Button0, 3) == Action::Standard && screen.meaning(Press::Button1, 3) == Action::Premium);
    screen.meaning(Press::Opened, 4), screen.paint(driver, world, {}, 4);
    CHECK(!on(Switch::Drawer) && !on(Switch::Choices));
}

TEST("a request that comes under the thumb is not taken by the press") {
    Driver driver(3);
    World world;
    world.player = {-1626, -497, 4};
    Screen screen;
    driver.press(Action::GoOnline, world), driver.press(Action::Standard, world);
    screen.paint(driver, world, {}, 1);
    world.seconds = 297, driver.tick(world), world.seconds = 300, driver.tick(world);
    CHECK(screen.paint(driver, world, {}, 300).page == pages::Shown::Request);
    CHECK(!screen.meaning(Press::Button0, 300.2) && screen.meaning(Press::Button0, 300.8) == Action::Accept);
}

TEST("the focus index moves once after each page change") {
    Driver driver(3);
    World world;
    Screen screen;
    screen.paint(driver, world, {}, 5);
    CHECK(screen.focus(5) == 0 && screen.focus(5.1) == 1 && screen.focus(5.3) == 0);
}

TEST("a crash hurts the passenger and braking doesn't") {
    Jolts jolts;
    double seconds = 0, harm = 0;
    float speed = 25;
    const auto ride = [&](float to) { harm += jolts.feel({seconds += 1.0 / 60, speed = to, true, false, false}); };
    ride(25);
    while (speed > 0.2f) ride(speed - 10.f / 60);
    CHECK(harm == 0);
    ride(20), harm = 0, ride(4);
    CHECK(harm > 0.3 && harm <= 0.5);
}

TEST("a fall and a swim count once") {
    Jolts jolts;
    jolts.feel({1, 2, false, false, false});
    CHECK(jolts.feel({1.02, 2, false, true, false}) > 0.1);
    CHECK(jolts.feel({1.04, 2, false, true, false}) == 0);
    CHECK(jolts.feel({1.06, 2, false, true, true}) > 0.3);
    jolts.forget();
    CHECK(jolts.feel({1.08, 0, true, true, true}) == 0);
}

int main() { return runTests(); }
