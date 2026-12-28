// Draws real places and roads on the app's little map: north is up, and everything that matters fits in.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

#include "rules/places.h"

namespace hotbox {

using Road = std::vector<Point>;

struct Pixel {
    static constexpr float kNowhere = -400;  // off the page
    float x = kNowhere, y = kNowhere;
};

inline float lengthOf(const Road& road) {
    float metres = 0;
    for (size_t i = 1; i < road.size(); i++) metres += flatDistance(road[i - 1], road[i]);
    return metres;
}

// COUNT points along the road, the same way apart.
inline Road evenly(const Road& road, size_t count) {
    if (road.size() < 2 || count < 2) return road;
    const float step = lengthOf(road) / static_cast<float>(count - 1);
    if (step <= 0) return {road.front()};
    Road points{road.front()};
    float left = step;
    for (size_t i = 1; i < road.size() && points.size() < count - 1; i++) {
        Point from = road[i - 1];
        for (float apart = flatDistance(from, road[i]); apart >= left && points.size() < count - 1; apart = flatDistance(from, road[i])) {
            const float part = left / apart;
            from = {from.x + (road[i].x - from.x) * part, from.y + (road[i].y - from.y) * part, from.z};
            points.push_back(from);
            left = step;
        }
        left -= flatDistance(from, road[i]);
    }
    points.push_back(road.back());
    return points;
}

inline size_t nearestOn(const Road& road, Point to) {
    size_t nearest = 0;
    for (size_t i = 1; i < road.size(); i++)
        if (flatDistance(road[i], to) < flatDistance(road[nearest], to)) nearest = i;
    return nearest;
}

struct Area {
    float left, top, right, bottom;
};

class Bounds {
public:
    void add(Point p) {
        low_ = isEmpty_ ? p : Point{std::min(low_.x, p.x), std::min(low_.y, p.y), 0};
        high_ = isEmpty_ ? p : Point{std::max(high_.x, p.x), std::max(high_.y, p.y), 0};
        isEmpty_ = false;
    }
    void add(const Road& road) {
        for (const Point& p : road) add(p);
    }
    Point low() const { return low_; }
    Point high() const { return high_; }
    Point middle() const { return {(low_.x + high_.x) / 2, (low_.y + high_.y) / 2, 0}; }
    float size() const { return std::max(high_.x - low_.x, high_.y - low_.y); }

private:
    Point low_, high_;
    bool isEmpty_ = true;
};

class Projection {
public:
    Projection(const Bounds& bounds, Area area) : middle_(bounds.middle()), x_((area.left + area.right) / 2), y_((area.top + area.bottom) / 2) {
        constexpr float kLeast = 120;  // metres across: two doors side by side aren't blown up
        const float wide = std::max(kLeast, bounds.high().x - bounds.low().x), high = std::max(kLeast, bounds.high().y - bounds.low().y);
        scale_ = std::min((area.right - area.left) / wide, (area.bottom - area.top) / high);
    }
    Pixel at(Point p) const { return {x_ + (p.x - middle_.x) * scale_, y_ - (p.y - middle_.y) * scale_}; }

private:
    Point middle_;
    float x_, y_, scale_;
};

}  // namespace hotbox
