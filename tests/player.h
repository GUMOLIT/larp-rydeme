// Someone who plays: presses buttons, lets time pass, and remembers what happened.
#pragma once
#include "../src/objective.h"
#include "../src/rules/driver.h"
#include "check.h"

using namespace hotbox;

inline const Point kPolloDiablo{-1626, -497, 4};

struct Player {
    Driver driver{7};
    World world;
    std::vector<Event> seen;

    explicit Player(uint64_t seed = 7) : driver(seed) { world.player = kPolloDiablo, driver.chances = kNothingUnusual; }
    void press(Action a) { driver.press(a, world), collect(); }
    bool isOn(Page page) const { return driver.page() == page; }
    void pass(double seconds) {
        for (double end = world.seconds + seconds; world.seconds < end;) world.seconds += 0.25, driver.tick(world), collect();
    }
    void collect() {
        for (Event e : driver.takeEvents()) seen.push_back(e);
    }
    bool saw(Event e) const { return std::find(seen.begin(), seen.end(), e) != seen.end(); }
    void start(Mode mode = Mode::ByOffer) { press(Action::GoOnline), press(mode == Mode::ByOffer ? Action::ByOffer : Action::ByTime); }
    void waitForOffer() {
        for (int i = 0; i < 400 && driver.page() != Page::Offer; i++) pass(0.5);
    }
    void goToTarget() { driver.target(world.player); }
    void pickUp() {
        press(Action::Accept), goToTarget(), press(Action::ArrivedAtStore), press(Action::AskStaff), pass(30), press(Action::ConfirmPickup);
    }
    void handOver() {
        goToTarget(), press(Action::ArrivedAtCustomer), press(Action::TakePhoto), press(Action::CompleteDelivery);
    }
};

// Goes online until an order comes that is as WANTED, and takes it to the restaurant.
template <typename Wanted>
Player atTheStore(Wanted wanted, const Chances& chances = kNothingUnusual) {
    for (uint64_t seed = 1;; seed++) {
        Player p(seed);
        p.driver.chances = chances;
        p.start(), p.waitForOffer();
        if (p.driver.page() != Page::Offer || !wanted(p.driver.offer())) continue;
        p.press(Action::Accept), p.goToTarget(), p.pass(40);
        return p;
    }
}
inline Player atTheCounter(Spot spot, bool inPerson, const Chances& chances = kNothingUnusual) {
    return atTheStore([=](const Offer& o) { return o.note().spot == spot && o.note().inPerson == inPerson && !o.askStaff; }, chances);
}
