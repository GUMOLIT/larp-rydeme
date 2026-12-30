// The line a mission would show for the step the driver is at. Empty without a ride.
#pragma once
#include <string>

#include "rules/driver.h"

namespace rydeme {

inline std::string objective(const Driver& driver, const World& world) {
    if (!driver.hasRide()) return "";
    const std::string passenger = driver.ride().who().name;
    if (!driver.onTrip() && !world.inCar) return "Get in a car with a free seat";
    if (!driver.onTrip() && world.freeSeats < 1 && world.passenger != Seat::Boarding) return "Get a car with a free seat";
    switch (driver.stage()) {
        case Page::ToPickup: return "Pick up " + passenger;
        case Page::AtPickup:
            if (driver.mayLeaveNoShow(world)) return "Nobody came. Leave with the fee in the RydeMe app, or keep waiting";
            if (world.passenger == Seat::NotHere) return "Wait for " + passenger;
            if (!world.standing) return "Stop near " + passenger;
            if (world.passenger == Seat::Unknown) return "Start the trip in the RydeMe app";
            return "Wait for " + passenger + " to get in";
        default: break;
    }
    if (driver.isLettingOut()) return "Let " + passenger + " get out";
    if (!world.inCar) return "Get back in the car";
    if (world.passenger == Seat::Waiting || world.passenger == Seat::Boarding) return "Wait for " + passenger + " to get in";
    if (driver.wantsOut()) return "Stop and let " + passenger + " out";
    if (driver.ride().dropoff.isNear(world.player)) return world.passenger == Seat::Unknown ? "Stop and end the trip in the RydeMe app" : "Stop to let " + passenger + " out";
    const char* name = driver.ride().dropoff.name;
    return "Drive " + passenger + " to " + (name ? name : "the destination");
}

}  // namespace rydeme
