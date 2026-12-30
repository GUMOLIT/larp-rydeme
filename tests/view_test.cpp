#include "../src/view.h"
#include "player.h"

namespace {
View look(const Player& p) {
    static const Surroundings around{"Ocean Drive", "Flagler Street", "Washington Avenue", 23, 50, 24 * 60 + 5};
    return paint(p.driver, p.world, around);
}
// Presses the button with this action as a player would: only when the page shows it.
bool click(Player& p, Action action) {
    for (const Button& button : look(p).buttons)
        if (button.action == action) return p.press(action), true;
    return false;
}
}  // namespace

TEST("money, clock and time read as people write them") {
    CHECK(dollars(0) == "$0.00" && dollars(1205) == "$12.05" && dollars(120475) == "$1,204.75" && dollars(123456789) == "$1,234,567.89");
    CHECK(clock(0) == "12:00 AM" && clock(12 * 60 + 5) == "12:05 PM" && clock(1440 + 61) == "1:01 AM" && clock(-10) == "11:50 PM");
    CHECK(countdown(44.2) == "0:45" && countdown(0) == "0:00" && stars(492) == "4.92" && stars(500) == "5.00");
}

TEST("every page has no more buttons than its layout has room for") {
    for (uint64_t seed = 1; seed < 60; seed++) {
        Player p(seed);
        const auto fits = [&] {
            const View v = look(p);
            CHECK(!v.buttons.empty() && static_cast<int>(v.buttons.size()) <= pages::kButtonsOn[static_cast<int>(v.page)]);
        };
        const auto go = [&](Action a) { CHECK(click(p, a)), fits(); };
        fits(), go(Action::OpenEarnings), go(Action::OpenHistory), go(Action::Back), go(Action::Back), go(Action::OpenRatings), go(Action::Back);
        go(Action::GoOnline), go(Action::Standard), go(Action::Pause), go(Action::Resume), p.waitForRequest(), fits();
        go(Action::Decline), go(Action::KeepRequest), go(Action::Accept), go(Action::OpenMessages), go(Action::AskWhere), p.pass(5), fits(), go(Action::Back);
        go(Action::OpenHelp), go(Action::PauseAfter), go(Action::Cancel), go(Action::KeepRide), go(Action::Back);
        p.goToTarget(), p.pass(0.5), fits();
        go(Action::StartTrip), go(Action::OpenHelp), go(Action::Back), p.goToTarget(), p.pass(0.5);
        go(Action::EndTrip), p.pass(0.5), fits(), go(Action::GoOffline), go(Action::CloseSummary);
        CHECK(p.isOn(Page::Home));
    }
}

TEST("a request says who, where and how much") {
    Player p;
    p.start(), p.waitForRequest();
    View v = look(p);
    const Ride& r = p.driver.ride();
    CHECK(v.text(pages::Text::RequestPay) == dollars(r.pay()) && v.text(pages::Text::Passenger) == r.who().name);
    CHECK(!v.text(pages::Text::RequestPickupPlace).empty() && !v.text(pages::Text::RequestDropoffPlace).empty());
    CHECK(v.text(pages::Text::RequestNote).find("Standard Ryde") == 0);
}

TEST("the page at the pickup follows the passenger") {
    Player p;
    p.accept(), p.goToTarget(), p.world.passenger = Seat::Waiting, p.pass(0.5);
    CHECK(look(p).text(pages::Text::MeetingTitle).find("sees you") != std::string::npos);
    p.world.standing = false;
    CHECK(look(p).text(pages::Text::MeetingTitle) == "Stop the car");
    p.world.passenger = Seat::Boarding;
    CHECK(look(p).text(pages::Text::MeetingTitle).find("getting in") != std::string::npos);
    p.world.passenger = Seat::NotHere;
    CHECK(look(p).on(pages::Switch::Waits));
}

TEST("no page of a whole job has an empty main line") {
    Player p;
    p.ride();
    View v = look(p);
    for (const auto t : {pages::Text::PaidTotal, pages::Text::PaidFare, pages::Text::Stars, pages::Text::Review, pages::Text::ShiftLine, pages::Text::Tier, pages::Text::TierHint, pages::Text::PremiumLine})
        CHECK(!v.text(t).empty());
}

int main() { return runTests(); }
