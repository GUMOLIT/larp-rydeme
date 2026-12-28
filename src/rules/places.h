#pragma once
#include <cmath>
#include <string>
#include <string_view>
#include <utility>

namespace hotbox {

struct Point {
    float x = 0, y = 0, z = 0;
};

inline float flatDistance(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }

// Streets are not straight: a delivery is about this much longer than the crow flies.
inline constexpr float kStreetFactor = 1.35f;
inline constexpr float kMetresPerMile = 1609.344f;
inline float streetMiles(Point a, Point b) { return flatDistance(a, b) * kStreetFactor / kMetresPerMile; }

inline int houseNumber(Point door) {
    const auto mixed = static_cast<unsigned>(std::lround(std::fabs(door.x) * 7 + std::fabs(door.y) * 13));
    return 100 + static_cast<int>(mixed % 890) * 10 + static_cast<int>(mixed % 5) * 2 + 1;
}

enum class Food { Burgers, Barbecue, Chicken, Tacos, Latin, Waffles, Seafood };

// The paper bag of a restaurant. Who has none of their own sends the order in one of Hotbox.
inline std::string bagOf(std::string_view shop) {
    constexpr std::pair<std::string_view, const char*> kBags[] = {{"Peewees", "pw"}, {"Marbles", "mb"}, {"Chacey's", "cy"}, {"Pollo Diablo", "pd"}, {"Taco Bomb", "tb"}, {"Hank's Waffles", "hw"}};
    const char* brand = "hotbox";
    for (const auto& [name, mark] : kBags)
        if (shop == name) brand = mark;
    return std::string("prop_am_food_bag_") + brand + "_01a";
}

// Someone of the staff at their place, and the way they look at a customer.
struct Station {
    Point staff;
    float facing = 0;

    Point ahead(float metres, float aside = 0) const {
        const float s = std::sin(facing), c = std::cos(facing);
        return {staff.x - s * metres + c * aside, staff.y + c * metres + s * aside, staff.z};
    }
};

struct Merchant {
    static constexpr float kCustomerStands = 2.2f, kCarStops = 3;
    static constexpr float kAtWindow = 4.5f, kAtSpeaker = 5;  // metres from the middle of a car; the game has 5 for its speakers

    const char* name;
    Food food;
    Station counter;
    Station window{};  // of the drive-through, where there is one
    Point speaker{};   // where its customers order

    bool hasWindow() const { return window.staff.x != 0; }
    Point inside() const { return counter.ahead(kCustomerStands); }
    Point lane() const { return window.ahead(kCarStops); }
};

// The game's restaurants with people behind the counter day and night, under the names it shows inside.
inline constexpr Merchant kMerchants[] = {
    {"Peewees", Food::Chicken, {{-1334.20f, 525.89f, 2.77f}, 0.49f}},
    {"Peewees", Food::Chicken, {{-1652.24f, -2375.18f, 5.03f}, 6.11f}, {{-1644.51f, -2367.50f, 4.94f}, 4.55f}, {-1665.28f, -2370.46f, 4.00f}},
    {"Peewees", Food::Chicken, {{-1387.82f, 2886.10f, 11.06f}, 3.22f}, {{-1394.19f, 2877.01f, 11.00f}, 1.65f}, {-1386.36f, 2898.33f, 10.25f}},
    {"Peewees", Food::Chicken, {{-160.85f, -69.05f, 3.37f}, 5.79f}},
    {"Marbles", Food::Burgers, {{-1278.49f, -803.15f, 3.57f}, 1.99f}, {{-1264.04f, -797.23f, 3.52f}, 5.21f}, {-1259.21f, -805.47f, 2.60f}},
    {"Marbles", Food::Burgers, {{-3081.25f, 4303.75f, 25.05f}, 0.52f}, {{-3080.48f, 4314.37f, 24.91f}, 5.33f}, {-3076.01f, 4300.44f, 24.01f}},
    {"Marbles", Food::Burgers, {{-4405.57f, 244.40f, 11.04f}, 1.46f}},
    {"Marbles", Food::Burgers, {{-1991.95f, -5334.19f, 6.19f}, 1.65f}},
    {"Chacey's", Food::Barbecue, {{-1763.69f, -2506.81f, 4.91f}, 0.37f}, {{-1761.27f, -2496.53f, 4.93f}, 5.08f}, {-1778.98f, -2519.23f, 3.95f}},
    {"Chacey's", Food::Barbecue, {{-2313.98f, 156.22f, 3.39f}, 0.33f}},
    {"Chacey's", Food::Barbecue, {{1589.61f, 297.53f, 3.11f}, 5.24f}},
    {"Pollo Diablo", Food::Chicken, {{-1627.15f, -488.73f, 3.11f}, 5.23f}},
    {"Pollo Diablo", Food::Chicken, {{-1396.80f, 6440.11f, 39.41f}, 4.46f}},
    {"Pollo Diablo", Food::Chicken, {{-2352.51f, -3265.88f, 10.66f}, 0.02f}},
    {"Pollo Diablo", Food::Chicken, {{-628.59f, 4846.15f, 24.28f}, 4.91f}},
    {"Taco Bomb", Food::Tacos, {{-5255.44f, 3526.15f, 65.30f}, 2.14f}},
    {"Taco Bomb", Food::Tacos, {{-4256.15f, 7171.04f, 65.76f}, 3.14f}},
    {"Taco Bomb", Food::Tacos, {{-1296.67f, 2535.96f, 11.17f}, 1.56f}},
    {"Taco Bomb", Food::Tacos, {{-22.91f, 4217.39f, 4.92f}, 1.83f}},
    {"Frank's Waffles", Food::Waffles, {{-1212.83f, -1224.16f, 3.00f}, 5.20f}},
    {"Hank's Waffles", Food::Waffles, {{-6190.28f, 4528.09f, 14.99f}, 2.67f}},
    {"Pulpo Rojo", Food::Latin, {{-1232.31f, 213.59f, 1.04f}, 4.78f}},
    {"Gator Shack", Food::Seafood, {{-5554.79f, -1453.68f, 40.42f}, 5.80f}},
};
inline constexpr int kMerchantCount = static_cast<int>(sizeof(kMerchants) / sizeof(kMerchants[0]));

// Front doors: the place on the step, and the way someone looks who comes out of the door.
struct Address {
    Point at;
    float facing;
};
inline constexpr Address kAddresses[] = {
#include "addresses.inc"
};
inline constexpr int kAddressCount = static_cast<int>(sizeof(kAddresses) / sizeof(kAddresses[0]));

// Doors at the back or the side of those houses.
inline constexpr Address kBackDoors[] = {
#include "backdoors.inc"
};

// Street corners and bus stops, for people who are out.
inline constexpr Point kCorners[] = {
#include "corners.inc"
};
inline constexpr int kCornerCount = static_cast<int>(sizeof(kCorners) / sizeof(kCorners[0]));

}  // namespace hotbox
