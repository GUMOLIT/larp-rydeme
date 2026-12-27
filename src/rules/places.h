#pragma once
#include <cmath>

namespace dasher {

struct Point {
    float x = 0, y = 0, z = 0;
};

inline float flatDistance(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }

// Streets are not straight: a delivery is about this much longer than the crow flies.
inline constexpr float kStreetFactor = 1.35f;
inline constexpr float kMetresPerMile = 1609.344f;
inline float streetMiles(Point a, Point b) { return flatDistance(a, b) * kStreetFactor / kMetresPerMile; }

enum class Food { Burgers, Chicken, Tacos, Waffles, Deli, Seafood, Ramen, Diner };
enum class Bag { Paper, BurgerShot, CluckinBell, TacoBomb, Waffles };

struct Merchant {
    const char* name;
    Food food;
    Bag bag;
    Point at;
};

inline constexpr Merchant kMerchants[] = {
    {"Burger Shot", Food::Burgers, Bag::BurgerShot, {-1338, 523, 3}},
    {"Burger Shot", Food::Burgers, Bag::BurgerShot, {-1772, -2512, 6}},
    {"Burger Shot", Food::Burgers, Bag::BurgerShot, {-1384, 2877, 3}},
    {"Burger Shot", Food::Burgers, Bag::BurgerShot, {505, -490, 5}},
    {"Cluckin' Bell", Food::Chicken, Bag::CluckinBell, {-1276, -807, 5}},
    {"Cluckin' Bell", Food::Chicken, Bag::CluckinBell, {-1654, -2369, 7}},
    {"Wigwam", Food::Burgers, Bag::Paper, {-1626, -497, 4}},
    {"Taco Bomb", Food::Tacos, Bag::TacoBomb, {-152, -91, 2}},
    {"Taco Bomb", Food::Tacos, Bag::TacoBomb, {-631, -1291, 2}},
    {"Taco Bomb", Food::Tacos, Bag::TacoBomb, {-5409, 1162, 58}},
    {"Taco Bomb", Food::Tacos, Bag::TacoBomb, {-5228, -3469, 8}},
    {"Frank's Waffles", Food::Waffles, Bag::Waffles, {-1398, 6435, 41}},
    {"Vintage Waffles", Food::Waffles, Bag::Waffles, {-6175, 4530, 14}},
    {"Perkins Deli", Food::Deli, Bag::Paper, {-339, 233, 2}},
    {"Perkins Deli", Food::Deli, Bag::Paper, {-700, -804, 2}},
    {"Poppy's", Food::Diner, Bag::Paper, {-762, -265, 6}},
    {"Lou's Diner", Food::Diner, Bag::Paper, {1744, 481, 4}},
    {"Mason's", Food::Seafood, Bag::Paper, {-6549, 3152, 5}},
    {"The Seafood Shack", Food::Seafood, Bag::Paper, {-1242, 192, 3}},
    {"Tiki Grill", Food::Seafood, Bag::Paper, {-1208, -154, 4}},
    {"Beach Ramen & Sushi", Food::Ramen, Bag::Paper, {1731, 844, 2}},
    {"Lakeside Diner", Food::Diner, Bag::Paper, {-5161, 6890, 40}},
    {"Roadside Diner", Food::Diner, Bag::Paper, {-5564, -1454, 44}},
};
inline constexpr int kMerchantCount = static_cast<int>(sizeof(kMerchants) / sizeof(kMerchants[0]));

// Front yards with a mailbox.
inline constexpr Point kAddresses[] = {
#include "addresses.inc"
};
inline constexpr int kAddressCount = static_cast<int>(sizeof(kAddresses) / sizeof(kAddresses[0]));

}  // namespace dasher
