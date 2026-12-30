// Where people are picked up and where they want to go. The lists are made from the files of the game by tools/places.
#pragma once
#include <cmath>
#include <string>
#include <vector>

namespace rydeme {

struct Point {
    float x = 0, y = 0, z = 0;
};

inline float flatDistance(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }

// Streets are not straight: a trip is about this much longer than the crow flies.
inline constexpr float kStreetFactor = 1.35f;
inline constexpr float kMetresPerMile = 1609.344f;
inline float streetMiles(Point a, Point b) { return flatDistance(a, b) * kStreetFactor / kMetresPerMile; }

inline int houseNumber(Point door) {
    const auto mixed = static_cast<unsigned>(std::lround(std::fabs(door.x) * 7 + std::fabs(door.y) * 13));
    return 100 + static_cast<int>(mixed % 890) * 10 + static_cast<int>(mixed % 5) * 2 + 1;
}

// When a place is full of people who need a ride home.
enum class Crowd { Lunch, Dinner, Night };

struct Venue {
    const char* name;
    Crowd crowd;
    Point at, curb;
};

// The game's restaurants, under the names it shows inside.
inline constexpr Venue kVenues[] = {
#include "venues.inc"
};
inline constexpr int kVenueCount = static_cast<int>(sizeof(kVenues) / sizeof(kVenues[0]));

// Where a person stands, where the car stops for them, and the way they look.
struct Spot {
    Point at, curb;
    float facing;
};

// The doors of homes, shops and offices.
inline constexpr Spot kAddresses[] = {
#include "addresses.inc"
};
inline constexpr int kAddressCount = static_cast<int>(sizeof(kAddresses) / sizeof(kAddresses[0]));

// Pavements along the streets of the towns.
inline constexpr Spot kPavements[] = {
#include "pavements.inc"
};
inline constexpr int kPavementCount = static_cast<int>(sizeof(kPavements) / sizeof(kPavements[0]));

enum class Kind { Pavement, Door, Venue };

// One end of a ride. AT is where the person is or goes, CURB where the car stops for them.
struct Stop {
    Kind kind = Kind::Pavement;
    Point at, curb;
    float facing = 0;
    int number = 0;            // of the house
    const char* name = nullptr;  // of the venue

    // How near the car has to come: a venue has a car park around it, a house a front yard.
    float reach() const { return kind == Kind::Venue ? 38.f : kind == Kind::Door ? 28.f : 18.f; }
    bool isNear(Point p) const { return flatDistance(p, curb) <= reach() || flatDistance(p, at) <= reach(); }
};
inline Stop pavementStop(const Spot& s) { return {Kind::Pavement, s.at, s.curb, s.facing, 0, nullptr}; }
inline Stop doorStop(const Spot& s) { return {Kind::Door, s.at, s.curb, s.facing, houseNumber(s.at), nullptr}; }
inline Stop venueStop(const Venue& v) { return {Kind::Venue, v.at, v.curb, 0, 0, v.name}; }

}  // namespace rydeme
