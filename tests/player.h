// Someone who plays: drives, presses buttons, lets time pass, and remembers what happened. The passenger does what they should.
#pragma once
#include "../src/objective.h"
#include "../src/rules/driver.h"
#include "check.h"

using namespace rydeme;

inline const Point kTown{-1626, -497, 4};

struct Player {
    Driver driver{7};
    World world;
    std::vector<Event> seen;

    explicit Player(uint64_t seed = 7) : driver(seed) {
        world.player = kTown, driver.chances = kNothingUnusual;
        world.inCar = world.standing = true, world.freeSeats = 3;
    }
    void press(Action a) { driver.press(a, world), collect(); }
    bool isOn(Page page) const { return driver.page() == page; }
    void pass(double seconds) {
        for (double end = world.seconds + seconds; world.seconds < end;) world.seconds += 0.25, driver.tick(world), collect();
    }
    void collect() {
        for (Event e : driver.takeEvents()) seen.push_back(e);
    }
    int times(Event e) const { return static_cast<int>(std::count(seen.begin(), seen.end(), e)); }
    bool saw(Event e) const { return times(e) > 0; }
    void start(Product product = Product::Standard) { press(Action::GoOnline), press(product == Product::Standard ? Action::Standard : Action::Premium); }
    void waitForRequest() {
        for (int i = 0; i < 400 && !isOn(Page::Request); i++) pass(0.5);
    }
    void goToTarget() { driver.target(world.player); }
    void accept() { start(), waitForRequest(), press(Action::Accept); }
    void pickUp() { goToTarget(), world.passenger = Seat::Waiting, pass(1), world.passenger = Seat::Boarding, pass(4), world.passenger = Seat::Inside, pass(1); }
    void dropOff() { goToTarget(), world.standing = true, pass(1), world.passenger = Seat::Leaving, pass(3), world.passenger = Seat::Out, pass(0.5); }
    void ride() { accept(), pickUp(), pass(20), dropOff(); }
};
