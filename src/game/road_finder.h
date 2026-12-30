// Ways along real roads. The game plans a trip for a car that doesn't exist, as it does for people on the move out of sight.
#pragma once
#include <vector>

#include "image.h"
#include "sdk/inc/natives.h"
#include "../road_book.h"

class RoadFinder {
public:
    void ask(const rydeme::RoadBook::Ask& ask) {
        if (!known()) return missing_.push_back(ask.leg);
        forget(ask.leg);
        const int id = PATHFIND::_SIMULATED_ROUTE_CREATE({ask.from.x, ask.from.y, ask.from.z}, {ask.to.x, ask.to.y, ask.to.z});
        trips_.push_back({ask.leg, id, 0});
    }

    void step(rydeme::RoadBook& book) {
        for (const rydeme::Leg leg : missing_) book.answer(leg, {});
        missing_.clear();
        for (size_t i = 0; i < trips_.size();) {
            Trip& trip = trips_[i];
            const bool isReady = PATHFIND::SIMULATED_ROUTE_IS_LOADED(trip.id) != FALSE;
            if (!isReady && ++trip.frames < kPatience) {
                i++;
                continue;
            }
            book.answer(trip.leg, isReady ? read(trip.id) : rydeme::Road{});
            PATHFIND::_SIMULATED_ROUTE_DELETE(trip.id);
            trips_.erase(trips_.begin() + static_cast<std::ptrdiff_t>(i));
        }
    }

private:
    struct Trip {
        rydeme::Leg leg;
        int id;
        int frames;
    };
    static constexpr int kPatience = 600;
    static constexpr int kPlaces = 64, kMostPoints = 8192;
    static constexpr uintptr_t kPool = 0x9df7ab0;
    // This function looks a trip up by its id, and names the pool on the way.
    static constexpr image::Place kFind{0x447e8d0, {0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0xC0, 0x00}};
    static constexpr uintptr_t kNamesPool = 0x447e957;

    static bool known() {
        static const bool all = [] {
            constexpr uint8_t kLoad[] = {0x48, 0x8B, 0x0D, 0x52, 0x91, 0x97, 0x05};
            return image::holds(kFind) && !std::memcmp(image::base() + kNamesPool, kLoad, sizeof(kLoad));
        }();
        return all;
    }

    void forget(rydeme::Leg leg) {
        for (size_t i = trips_.size(); i-- > 0;) {
            if (trips_[i].leg != leg) continue;
            PATHFIND::_SIMULATED_ROUTE_DELETE(trips_[i].id);
            trips_.erase(trips_.begin() + static_cast<std::ptrdiff_t>(i));
        }
    }

    template <typename Value>
    static Value at(const uint8_t* object, size_t offset) {
        Value value;
        std::memcpy(&value, object + offset, sizeof(value));
        return value;
    }

    static rydeme::Road read(int id) {
        const uint8_t* pool = at<const uint8_t*>(image::base(), kPool);
        if (!pool) return {};
        const uint8_t* trip = at<const uint8_t*>(pool, 0);
        const uint32_t size = at<uint32_t>(pool, 8);
        if (!trip || size < 0xb0 || size > 0x1000) return {};
        for (int i = 0; i < kPlaces; i++, trip += size) {
            if (at<int>(trip, 0xa0) != id) continue;
            const uint8_t* points = at<const uint8_t*>(trip, 0x78);
            const int count = at<int>(trip, 0x88);
            if (!points || count < 2 || count > kMostPoints) return {};
            rydeme::Road road(static_cast<size_t>(count));
            std::memcpy(road.data(), points, road.size() * sizeof(rydeme::Point));
            return road;
        }
        return {};
    }
    static_assert(sizeof(rydeme::Point) == 12);

    std::vector<Trip> trips_;
    std::vector<rydeme::Leg> missing_;
};
