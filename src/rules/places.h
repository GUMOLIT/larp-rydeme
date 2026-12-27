#pragma once
#include <cmath>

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

enum class Food { Burgers, Chicken, Latin, Waffles, Deli, Seafood, Ramen, Diner, Pizza, Cakes };

struct Merchant {
    const char* name;
    Food food;
    Point at;
};

// As the signs over their doors say.
inline constexpr Merchant kMerchants[] = {
    {"Peewees", Food::Chicken, {-1338, 523, 3}},
    {"Chacey's", Food::Latin, {-1772, -2512, 6}},
    {"Peewees", Food::Chicken, {-1384, 2877, 8}},
    {"Soul Station Restaurant", Food::Diner, {505, -490, 5}},
    {"Marbles", Food::Burgers, {-1276, -807, 5}},
    {"Peewees", Food::Chicken, {-1654, -2369, 7}},
    {"Pollo Diablo", Food::Chicken, {-1626, -497, 4}},
    {"High Five Grill House", Food::Burgers, {-152, -91, 2}},
    {"Simon's Cafe", Food::Burgers, {-631, -1291, 2}},
    {"Sea Brisket", Food::Seafood, {-5228, -3469, 8}},
    {"Frank's Waffles", Food::Waffles, {-1398, 6435, 41}},
    {"Hank's Waffles", Food::Waffles, {-6175, 4530, 14}},
    {"Shoreline Market", Food::Deli, {-339, 233, 2}},
    {"Cut 'n Run", Food::Pizza, {-700, -804, 2}},
    {"Poppy's Cakes", Food::Cakes, {-762, -265, 6}},
    {"Lou's Diner", Food::Diner, {1744, 481, 4}},
    {"Mason's", Food::Seafood, {-6549, 3152, 5}},
    {"Pulpo Rojo", Food::Seafood, {-1242, 192, 3}},
    {"El Pescado Picante", Food::Seafood, {-1208, -154, 4}},
    {"Ramen", Food::Ramen, {1731, 844, 2}},
    {"Lakeside Diner", Food::Diner, {-5161, 6890, 40}},
    {"Gator Shack", Food::Seafood, {-5564, -1454, 40}},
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

// Street corners and bus stops, for people who are out.
inline constexpr Point kCorners[] = {
#include "corners.inc"
};
inline constexpr int kCornerCount = static_cast<int>(sizeof(kCorners) / sizeof(kCorners[0]));

}  // namespace hotbox
