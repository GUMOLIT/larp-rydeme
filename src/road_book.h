// Which ways the map needs, and the roads the game found for them. A way that the game doesn't know is a straight line.
#pragma once
#include <array>
#include <optional>

#include "road_map.h"
#include "rules/driver.h"

namespace hotbox {

enum class Leg { ToStore, ToDoor, ToSecondDoor, Street0, Street1, Street2, Street3 };
inline constexpr size_t kLegs = 7, kWays = 3, kStreets = 4;

class RoadBook {
public:
    struct Ask {
        Leg leg;
        Point from, to;
    };

    // Decides what is needed now, and returns what has to be looked up.
    std::vector<Ask> update(const Driver& driver, const World& world) {
        wants_ = {};
        if (const Offer* order = offered(driver)) {
            const Point from = driver.askedFrom();
            want(Leg::ToStore, {from, order->store}), want(Leg::ToDoor, {order->store, order->door});
            if (!order->later.empty()) want(Leg::ToSecondDoor, {order->door, order->later.front().door});
        } else if (Point to; driver.target(to)) {
            want(driver.hasFood() ? Leg::ToDoor : Leg::ToStore, {world.player, to, true});
        } else if (const std::vector<int> hot = hotspots(world.player, world.hour); !hot.empty()) {
            want(Leg::ToStore, {world.player, kMerchants[static_cast<size_t>(hot.front())].inside(), true});
        }
        std::vector<Ask> asks;
        for (size_t i = 0; i < kWays; i++) lookUp(i, world, asks);
        if (hasWays()) wantStreets();
        for (size_t i = kWays; i < kLegs; i++) lookUp(i, world, asks);
        return asks;
    }

    void answer(Leg leg, Road road) {
        Entry& entry = entries_[index(leg)];
        entry.isAnswered = true;
        if (road.size() > 1) entry.road = std::move(road);
    }

    // Empty when the leg isn't needed now.
    Road road(Leg leg) const {
        const std::optional<Want>& want = wants_[index(leg)];
        if (!want) return {};
        const Entry& entry = entries_[index(leg)];
        if (!entry.road.empty()) return entry.road;
        return leg < Leg::Street0 ? Road{want->from, want->to} : Road{};
    }

    // The miles of an order that nobody has seen yet, once the game has found its whole way.
    std::optional<float> milesOf(const Driver& driver) const {
        if (!driver.coming() || !hasWays()) return {};
        float metres = 0;
        for (size_t i = 0; i < kWays; i++) {
            if (!wants_[i]) continue;
            if (entries_[i].road.empty()) return {};
            metres += lengthOf(entries_[i].road);
        }
        return metres / kMetresPerMile;
    }

    // Along the road from the driver to the customer they are on the way to. 0 while the game has found none.
    float metresLeft(const Driver& driver, const World& world) const {
        const size_t leg = index(Leg::ToDoor);
        const Road& road = entries_[leg].road;
        if (driver.stage() != Page::ToCustomer || !wants_[leg] || !wants_[leg]->isDriven || road.empty()) return 0;
        const auto here = road.begin() + static_cast<std::ptrdiff_t>(nearestOn(road, world.player));
        return flatDistance(world.player, *here) + lengthOf(Road(here, road.end()));
    }

private:
    struct Want {
        Point from, to;
        bool isDriven = false;  // it starts wherever the driver is
    };
    struct Entry {
        Point from, to;
        Road road;
        double askedAt = 0;
        bool isAsked = false, isAnswered = false;
    };
    static constexpr float kSamePlace = 60, kOffRoute = 120;
    static constexpr double kAsksAgainAfter = 6;

    static size_t index(Leg leg) { return static_cast<size_t>(leg); }
    static const Offer* offered(const Driver& driver) {
        if (driver.coming()) return driver.coming();
        return driver.extra() || driver.stage() == Page::Offer ? &driver.asked() : nullptr;
    }
    void want(Leg leg, Want what) { wants_[index(leg)] = what; }

    void lookUp(size_t i, const World& world, std::vector<Ask>& asks) {
        if (!wants_[i]) return;
        const Want& want = *wants_[i];
        Entry& entry = entries_[i];
        const bool isSameEnd = entry.isAsked && flatDistance(entry.to, want.to) < kSamePlace;
        const bool isSameStart = want.isDriven ? isOnRoute(entry, world.player) : flatDistance(entry.from, want.from) < kSamePlace;
        if (isSameEnd && isSameStart) return;
        if (isSameEnd && want.isDriven && world.seconds - entry.askedAt < kAsksAgainAfter) return;
        Road kept = isSameEnd && want.isDriven ? entry.road : Road{};
        entry = {want.from, want.to, std::move(kept), world.seconds, true, false};
        asks.push_back({static_cast<Leg>(i), want.from, want.to});
    }
    static bool isOnRoute(const Entry& entry, Point player) {
        if (entry.road.empty()) return !entry.isAnswered;
        return flatDistance(entry.road[nearestOn(entry.road, player)], player) < kOffRoute;
    }

    bool hasWays() const {
        bool any = false;
        for (size_t i = 0; i < kWays; i++) {
            if (wants_[i] && !entries_[i].isAnswered) return false;
            any = any || wants_[i];
        }
        return any;
    }

    // The streets around are ways across the map from edge to edge.
    void wantStreets() {
        Bounds bounds;
        for (size_t i = 0; i < kWays; i++)
            if (wants_[i]) bounds.add(road(static_cast<Leg>(i)));
        const Point m = bounds.middle();
        if (flatDistance(m, streetsAround_) > bounds.size() / 4 || std::fabs(bounds.size() - streetsAcross_) > bounds.size() / 3) streetsAround_ = m, streetsAcross_ = bounds.size();
        const float r = std::max(150.f, streetsAcross_ * 0.6f), c = r * 0.7f;
        const Point o = streetsAround_;
        const auto way = [&](Leg leg, float x, float y) { want(leg, {{o.x - x, o.y - y, o.z}, {o.x + x, o.y + y, o.z}}); };
        way(Leg::Street0, r, 0), way(Leg::Street1, 0, r), way(Leg::Street2, c, c), way(Leg::Street3, c, -c);
    }

    std::array<std::optional<Want>, kLegs> wants_;
    std::array<Entry, kLegs> entries_;
    Point streetsAround_;
    float streetsAcross_ = 0;
};

}  // namespace hotbox
