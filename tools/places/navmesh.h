// Reads the ground people of the game walk on: tiles of 128 m, each a mesh of polygons with a few marks.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace nav {

inline constexpr float kTile = 128;

struct Vec {
    float x = 0, y = 0, z = 0;
};

struct Polygon {
    std::vector<Vec> corners;
    bool isPavement = false, isRoad = false, isCurb = false, isCovered = false;

    // The height of the ground at a place inside, or FALSE.
    bool heightAt(float x, float y, float& z) const {
        for (size_t i = 1; i + 1 < corners.size(); i++) {
            const Vec &a = corners[0], &b = corners[i], &c = corners[i + 1];
            const float all = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
            if (std::fabs(all) < 1e-6f) continue;
            const float u = ((b.y - c.y) * (x - c.x) + (c.x - b.x) * (y - c.y)) / all, v = ((c.y - a.y) * (x - c.x) + (a.x - c.x) * (y - c.y)) / all;
            constexpr float kEdge = -1e-4f;
            if (u >= kEdge && v >= kEdge && u + v <= 1 - kEdge) return z = u * a.z + v * b.z + (1 - u - v) * c.z, true;
        }
        return false;
    }
};

class Tile {
public:
    // Which tile a file holds, from its first bytes.
    static bool numberOf(const std::string& path, std::pair<int, int>& tile) {
        std::ifstream file(path, std::ios::binary);
        uint32_t number = 0;
        if (!file.seekg(0xc8) || !file.read(reinterpret_cast<char*>(&number), sizeof(number))) return false;
        tile = {static_cast<int>(number % 512) - 256, static_cast<int>(number / 512) - 256};
        return true;
    }

    explicit Tile(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        bytes_.assign(std::istreambuf_iterator<char>(file), {});
        const size_t box = pointer(0xa0);
        low_ = {at<float>(box), at<float>(box + 4), at<float>(box + 8)};
        const float height = at<float>(box + 24) - low_.z;
        std::vector<Vec> points;
        each(0x70, 6, [&](size_t p) { points.push_back({low_.x + part(p) * kTile, low_.y + part(p + 2) * kTile, low_.z + part(p + 4) * height}); });
        std::vector<uint16_t> order;
        each(0x80, 2, [&](size_t p) { order.push_back(at<uint16_t>(p)); });
        each(0x98, 44, [&](size_t p) {
            const uint32_t span = at<uint32_t>(p + 4), kind = at<uint32_t>(p + 24), ground = at<uint32_t>(p + 32);
            Polygon polygon;
            polygon.isCovered = at<uint32_t>(p + 8) >> 3 & 1;
            polygon.isPavement = kind >> 12 & 1;
            polygon.isRoad = ground >> 23 & 1;
            polygon.isCurb = ground >> 29 & 1;
            for (uint32_t i = span >> 4; i < (span >> 4) + (span & 15) && i < order.size(); i++)
                if (order[i] < points.size()) polygon.corners.push_back(points[order[i]]);
            if (polygon.corners.size() >= 3) add(std::move(polygon));
        });
        bytes_ = {};
    }

    // The ground at a place, on the floor next to height Z.
    const Polygon* groundAt(float x, float y, float z, float step, float& height) const {
        const int i = cell(x - low_.x), j = cell(y - low_.y);
        const Polygon* best = nullptr;
        for (const uint32_t k : cells_[static_cast<size_t>(j * kCells + i)]) {
            float h = 0;
            if (!polygons_[k].heightAt(x, y, h) || std::fabs(h - z) > step || (best && std::fabs(height - z) <= std::fabs(h - z))) continue;
            best = &polygons_[k], height = h;
        }
        return best;
    }

    // Every place of a grid of STEP that has pavement under the open sky.
    template <class See> void pavement(float step, See see) const {
        for (const Polygon& p : polygons_) {
            if (!p.isPavement || p.isRoad || p.isCurb || p.isCovered) continue;
            const auto [west, east] = std::minmax_element(p.corners.begin(), p.corners.end(), [](Vec a, Vec b) { return a.x < b.x; });
            const auto [south, north] = std::minmax_element(p.corners.begin(), p.corners.end(), [](Vec a, Vec b) { return a.y < b.y; });
            for (float x = std::ceil(west->x / step) * step; x <= east->x; x += step)
                for (float y = std::ceil(south->y / step) * step; y <= north->y; y += step)
                    if (float z = 0; p.heightAt(x, y, z)) see(Vec{x, y, z});
        }
    }

private:
    static constexpr int kCells = 64;
    static int cell(float along) { return std::clamp(static_cast<int>(along / kTile * kCells), 0, kCells - 1); }

    void add(Polygon polygon) {
        Vec low = polygon.corners[0], high = low;
        for (const Vec& c : polygon.corners) low.x = std::min(low.x, c.x), low.y = std::min(low.y, c.y), high.x = std::max(high.x, c.x), high.y = std::max(high.y, c.y);
        for (int j = cell(low.y - low_.y); j <= cell(high.y - low_.y); j++)
            for (int i = cell(low.x - low_.x); i <= cell(high.x - low_.x); i++) cells_[static_cast<size_t>(j * kCells + i)].push_back(static_cast<uint32_t>(polygons_.size()));
        polygons_.push_back(std::move(polygon));
    }

    template <class T> T at(size_t place) const {
        T value{};
        if (place + sizeof(T) <= bytes_.size()) std::memcpy(&value, bytes_.data() + place, sizeof(T));
        return value;
    }
    size_t pointer(size_t place) const { return at<uint64_t>(place) & 0xfffffff; }
    float part(size_t place) const { return static_cast<float>(at<uint16_t>(place)) / 65535.f; }

    // The game keeps a long list in pieces.
    template <class Read> void each(size_t list, size_t size, Read read) const {
        const size_t header = pointer(list), pieces = pointer(header + 16);
        for (uint32_t i = 0; i < at<uint32_t>(header + 32); i++) {
            const size_t start = pointer(pieces + i * 16);
            for (uint32_t k = 0; k < at<uint32_t>(pieces + i * 16 + 8); k++) read(start + k * size);
        }
    }

    Vec low_;
    std::vector<char> bytes_;
    std::vector<Polygon> polygons_;
    std::vector<std::vector<uint32_t>> cells_ = std::vector<std::vector<uint32_t>>(kCells * kCells);
};

}  // namespace nav
