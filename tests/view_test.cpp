#include "../src/view.h"
#include "check.h"

using namespace hotbox;

namespace {
View look(const Driver& driver, const World& world) {
    static const Surroundings around{"Ocean Drive", "Flagler Street", "Washington Avenue", 23, 50, 24 * 60 + 5};
    return paint(driver, world, around);
}

struct Walk {
    Driver driver;
    World world;
    explicit Walk(uint64_t seed) : driver(seed) { world.player = {-1626, -497, 4}, world.hour = 18, driver.chances = kNothingUnusual; }

    // Presses the button with this action as a player would: only when the page shows it.
    bool press(Action action) {
        for (const Button& button : look(driver, world).buttons)
            if (button.action == action) return driver.press(action, world), true;
        return false;
    }
    void pass(double seconds) { world.seconds += seconds, driver.tick(world); }
};
}  // namespace

TEST("money, clock and time read as people write them") {
    CHECK(dollars(0) == "$0.00" && dollars(1205) == "$12.05" && dollars(120475) == "$1,204.75" && dollars(123456789) == "$1,234,567.89");
    CHECK(wholeDollars(1200) == "$1,200");
    CHECK(clock(0) == "12:00 AM" && clock(12 * 60 + 5) == "12:05 PM" && clock(1440 + 61) == "1:01 AM" && clock(-10) == "11:50 PM");
    CHECK(countdown(44.2) == "0:45" && countdown(0) == "0:00");
    CHECK(duration(59) == "0 min" && duration(3720) == "1 hr 2 min");
    CHECK(plural(1, "item", "items") == "1 item" && plural(2, "item", "items") == "2 items");
}

TEST("every page has the buttons its layout has room for") {
    for (uint64_t seed = 1; seed < 40; seed++) {
        Walk w(seed);
        const auto fits = [&] {
            const View v = look(w.driver, w.world);
            CHECK(static_cast<int>(v.buttons.size()) == pages::kButtonsOn[static_cast<int>(v.page)]);
        };
        fits(), w.press(Action::OpenEarnings), fits(), w.press(Action::OpenHistory), fits(), w.press(Action::Back), fits(), w.press(Action::Back), w.press(Action::OpenRatings), fits(), w.press(Action::Back);
        CHECK(w.press(Action::GoOnline)), fits();
        CHECK(w.press(Action::ByOffer)), fits();
        CHECK(w.press(Action::Pause)), fits();
        CHECK(w.press(Action::Resume)), w.pass(200), w.pass(3), fits();
        CHECK(w.press(Action::Decline)), fits();
        CHECK(w.press(Action::KeepOffer)), CHECK(w.press(Action::Accept)), fits();
        CHECK(w.press(Action::OpenHelp)), fits(), CHECK(w.press(Action::OpenMessages)), fits();
        CHECK(w.press(Action::Back)), CHECK(w.press(Action::Unassign)), fits();
        CHECK(w.press(Action::KeepOrder)), CHECK(w.press(Action::Back));
        w.driver.target(w.world.player);
        CHECK(w.press(Action::ArrivedAtStore)), fits(), w.pass(60), w.driver.press(Action::AskStaff, w.world);
        CHECK(w.press(Action::ConfirmPickup)), fits();
        w.driver.target(w.world.player);
        CHECK(w.press(Action::ArrivedAtCustomer)), fits(), w.press(Action::TakePhoto), fits();
        CHECK(look(w.driver, w.world).text(pages::Text::PhotoHint) == (w.driver.photoTaken() ? "Photo sent to the customer" : "Show the bag where you left it"));
        CHECK(w.press(Action::CompleteDelivery)), fits();
        CHECK(w.press(Action::GoOffline)), fits();
        CHECK(w.press(Action::CloseSummary));
        CHECK(w.driver.page() == Page::Home);
    }
}

TEST("an order keeps its address and its due time to the end") {
    Walk w(5);
    w.press(Action::GoOnline), w.press(Action::ByOffer), w.pass(200), w.pass(3);
    const double due = w.driver.dueAt();
    w.pass(20), w.press(Action::Accept), w.driver.target(w.world.player), w.press(Action::ArrivedAtStore), w.pass(60), w.press(Action::ConfirmPickup);
    const std::string before = look(w.driver, w.world).text(pages::Text::DoorPlace);
    Point door;
    w.driver.target(door), door.x += 12, door.y -= 9, w.driver.placeTarget(door);
    CHECK(look(w.driver, w.world).text(pages::Text::DoorPlace) == before);
    CHECK(before.find("Washington Avenue") != std::string::npos);
    CHECK(w.driver.dueAt() == due);
    CHECK(look(w.driver, w.world).text(pages::Text::Deadline) == "Deliver by 12:05 AM");
}

TEST("only one of the two Backs is on") {
    Walk w(3);
    CHECK(look(w.driver, w.world).on(pages::Switch::BackOutside) && !look(w.driver, w.world).on(pages::Switch::BackInside));
    w.press(Action::OpenRatings);
    CHECK(!look(w.driver, w.world).on(pages::Switch::BackOutside) && look(w.driver, w.world).on(pages::Switch::BackInside));
}

TEST("nothing a page can show is longer than a label holds") {
    for (uint64_t seed = 1; seed < 200; seed++) {
        Walk w(seed);
        w.press(Action::GoOnline), w.press(seed % 2 ? Action::ByOffer : Action::ByTime), w.pass(200), w.pass(3), w.press(Action::Accept);
        for (const std::string& text : look(w.driver, w.world).texts) CHECK(text.size() < 200);
    }
}

TEST("a deadline past midnight reads as the next morning") {
    Walk w(5);
    w.press(Action::GoOnline), w.press(Action::ByOffer), w.pass(200), w.pass(3);
    CHECK(look(w.driver, w.world).text(pages::Text::OfferTrip).find("AM") != std::string::npos);
}

TEST("the level's hint names the first thing that is missing") {
    Record record;
    record.lifetime = 9;
    CHECK(tierNeeds(record) == "1 more delivery to get a level");
    record.lifetime = 40;
    CHECK(record.tier() == Tier::RedHot && tierNeeds(record).find("needs") == std::string::npos);
    for (int i = 0; i < 100; i++) record.accepted.add(i % 4 != 0);
    CHECK(record.tier() == Tier::Warm && tierNeeds(record) == "Hot needs 85% acceptance");
    for (int i = 0; i < 6; i++) record.completed.add(0);
    CHECK(record.tier() == Tier::Plain && tierNeeds(record) == "Warm needs 95% completion");
}

TEST("the second refusal of an hour is announced before it is made") {
    Walk w(4);
    w.press(Action::GoOnline), w.press(Action::ByTime), w.pass(200), w.pass(3), w.press(Action::Decline);
    CHECK(look(w.driver, w.world).text(pages::Text::DeclineWords).find("second") == std::string::npos);
    w.press(Action::ReallyDecline), w.pass(200), w.pass(3), w.press(Action::Decline);
    CHECK(look(w.driver, w.world).text(pages::Text::DeclineWords).find("second") != std::string::npos);
}

TEST("two customers share the store page, and each has the drop-off page alone") {
    for (uint64_t seed = 1; seed < 400; seed++) {
        Walk w(seed);
        w.driver.chances.twoStops = 1;
        w.press(Action::GoOnline), w.press(Action::ByOffer), w.pass(200), w.pass(3);
        if (w.driver.offer().later.empty()) continue;
        const std::string first = w.driver.offer().who().name, second = w.driver.offer().later.front().who().name;
        CHECK(look(w.driver, w.world).text(pages::Text::OfferDropoffTitle) == "2 customer dropoffs");
        CHECK(look(w.driver, w.world).text(pages::Text::Names) == first + " + " + second);
        CHECK(look(w.driver, w.world).text(pages::Text::Customer) == first);
        return;
    }
    CHECK(false);
}

TEST("a PIN reads digit by digit, and its page offers three of them") {
    CHECK(spaced(4821) == "4 8 2 1");
    for (uint64_t seed = 1; seed < 100; seed++) {
        Walk w(seed);
        w.driver.chances.pin = 1;
        w.press(Action::GoOnline), w.press(Action::ByOffer), w.pass(200), w.pass(3), w.press(Action::Accept);
        if (!w.driver.offer().pin) continue;
        w.driver.target(w.world.player), w.pass(1), w.pass(60), w.driver.press(Action::AskStaff, w.world), w.press(Action::ConfirmPickup);
        w.driver.target(w.world.player), w.pass(1);
        CHECK(look(w.driver, w.world).on(pages::Switch::NeedsCustomer) && !look(w.driver, w.world).on(pages::Switch::NeedsPhoto));
        CHECK(w.press(Action::CompleteDelivery) && w.driver.page() == Page::PinCode);
        const View v = look(w.driver, w.world);
        CHECK(v.buttons.size() == 4 && v.buttons[0].label.size() == 7 && v.buttons[3].action == Action::AskPinAgain);
        return;
    }
    CHECK(false);
}

int main() { return runTests(); }
