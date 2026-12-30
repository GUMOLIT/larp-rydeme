// The ride out in the world: the marker, the route, and the passenger.
#pragma once
#include <optional>
#include <string>

#include "sdk/inc/natives.h"
#include "../names.h"
#include "../rules/driver.h"
#include "passenger.h"
#include "route.h"
#include "street.h"

class Trip {
public:
    struct Wishes {
        bool guide = true, passengers = true;
    };

    explicit Trip(Wishes wishes) : wishes_(wishes) {}

    std::string pickupStreet, dropoffStreet;

    static Vector3 vec(rydeme::Point p) { return {p.x, p.y, p.z}; }
    static rydeme::Point point(Vector3 v) { return {v.x, v.y, v.z}; }

    // Where the passenger is now, for the rules.
    rydeme::Seat look(const rydeme::Driver& driver, const rydeme::World& world, Entity vehicle) const {
        using rydeme::Seat;
        if (!driver.hasRide() || leg_ == Leg::None) return Seat::Unknown;
        if (!wishes_.passengers || passenger_.wasRefused()) return Seat::Unknown;
        if (!driver.onTrip() && !driver.ride().comes) return Seat::NotHere;
        if (!passenger_.isHere()) return wasHere_ ? Seat::Lost : driver.onTrip() ? Seat::Unknown : Seat::NotHere;
        if (passenger_.isDead() || (driver.onTrip() && flatDistance(world.player, passenger_.at()) > kAbandoned)) return Seat::Lost;
        if (driver.isLettingOut()) return passenger_.isInAny() ? Seat::Leaving : Seat::Out;
        if (passenger_.isIn(vehicle) || (driver.onTrip() && !world.inCar && passenger_.isInAny())) return Seat::Inside;
        return passenger_.isBoarding() ? Seat::Boarding : Seat::Waiting;
    }

    void follow(rydeme::Driver& driver, const rydeme::World& world, Ped player, Entity vehicle) {
        const Leg leg = driver.onTrip() ? Leg::Dropoff : driver.hasRide() ? Leg::Pickup : Leg::None;
        if (leg != leg_ || (leg == Leg::Pickup && driver.shift().accepted != ride_)) begin(leg, driver);
        if (leg == Leg::None) {
            if (leadsTo_ && flatDistance(world.player, *leadsTo_) < kThere) route_.end(), leadsTo_.reset();
            return;
        }
        nameOnArrival(driver, world);
        if (!wishes_.passengers) return;
        if (leg == Leg::Pickup) meet(driver, world, player);
        carry(driver, world, vehicle);
    }

    void passengerSays(Ped player, uint32_t occasion) const { passenger_.say(player, occasion); }

    // The streets of a request, before it is taken.
    void nameStreets(const rydeme::Ride& ride) {
        pickupStreet = nameOf(ride.pickup), dropoffStreet = nameOf(ride.dropoff);
    }

    // Without a ride: the way to a place, until the driver is there.
    void leadTo(rydeme::Point place) { route_.begin(vec(place)), leadsTo_ = place; }

    void lead(const rydeme::Driver& driver) {
        rydeme::Point target;
        if (driver.target(target)) route_.begin(vec(target));
    }

private:
    enum class Leg { None, Pickup, Dropoff };
    static constexpr float kLookFrom = 150;     // the ground this near is loaded
    static constexpr float kSeen = 45, kStillComes = 25;
    static constexpr float kAbandoned = 150, kThere = 40;

    static std::string nameOf(const rydeme::Stop& stop) { return stop.kind == rydeme::Kind::Pavement ? street::cornerNear(stop.at) : street::nameNear(stop.at); }

    void begin(Leg leg, const rydeme::Driver& driver) {
        if (marker_) mapMarkerRemove(marker_), marker_ = 0;
        if (leg != Leg::Dropoff) passenger_.leave(), wasHere_ = false;
        leg_ = leg;
        ride_ = driver.shift().accepted;
        leadsTo_.reset();
        isNamed_ = false;
        if (leg == Leg::None) return route_.end();
        // The game may not know the roads far away yet, so an unnamed street is asked for again on arrival.
        if (pickupStreet.empty() || dropoffStreet.empty()) nameStreets(driver.ride());
        constexpr uint32_t kLabel = names::joaat("larprydeme_marker");
        const char* venue = driver.stop().name;
        textLabelSet(kLabel, leg == Leg::Pickup ? driver.ride().who().name : venue ? venue : "Drop-off");
        marker_ = mapMarkerAdd(vec(driver.stop().curb), VH_MARKER_OBJECTIVE);
        if (marker_) mapMarkerName(marker_, kLabel);
        if (wishes_.guide) lead(driver);
    }

    // The game may not know the streets far away. Near the place it does.
    void nameOnArrival(const rydeme::Driver& driver, const rydeme::World& world) {
        if (isNamed_ || flatDistance(world.player, driver.stop().at) > kLookFrom) return;
        isNamed_ = true;
        if (pickupStreet.empty() || dropoffStreet.empty()) nameStreets(driver.ride());
    }

    // Nobody sees the passenger appear: they stand there from afar. After a jump close to them they come unseen, or late.
    void meet(const rydeme::Driver& driver, const rydeme::World& world, Ped player) {
        if (!driver.ride().comes) return;
        const rydeme::Stop& stop = driver.ride().pickup;
        const float away = flatDistance(world.player, stop.at);
        if (!passenger_.isHere() && !wasHere_ && away < kLookFrom && (away > kSeen || away < kStillComes || !CAM::IS_SPHERE_VISIBLE(vec(stop.at), 1.5f))) {
            passenger_.come(driver.ride(), vec(stop.at), stop.facing);
            wasHere_ = passenger_.isHere();
        }
        if (away < kSeen && !passenger_.isBoarding() && !passenger_.isInAny()) passenger_.lookOutFor(player, world.seconds);
    }

    // In when the car stands near them, out when the rules say so.
    void carry(const rydeme::Driver& driver, const rydeme::World& world, Entity vehicle) {
        if (!passenger_.isHere() || passenger_.isDead()) return;
        if (driver.isLettingOut()) return passenger_.getOut(world.seconds);
        if (passenger_.isIn(vehicle)) return passenger_.sit(vehicle);
        if (driver.stage() == rydeme::Page::ToPickup || !world.inCar) return passenger_.stay();
        const float reach = driver.onTrip() ? 30 : driver.ride().pickup.reach() + 14;
        if (world.standing && flatDistance(world.player, passenger_.at()) < reach) passenger_.getIn(vehicle, world.seconds);
        else if (world.speed > 3) passenger_.stay();
    }

    Wishes wishes_;
    Route route_;
    std::optional<rydeme::Point> leadsTo_;
    Leg leg_ = Leg::None;
    int marker_ = 0, ride_ = 0;
    bool isNamed_ = false, wasHere_ = false;
    Passenger passenger_;
};
