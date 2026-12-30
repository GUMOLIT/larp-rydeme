// The streets of the game, from its files: the ground, and what stands on it.
#pragma once
#include <array>
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <queue>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <unordered_map>
#include <vector>

#include "navmesh.h"

using nav::Vec;

inline float flat(Vec a, Vec b) { return std::hypot(a.x - b.x, a.y - b.y); }

// One of TURNS places on a circle.
inline Vec onCircle(Vec middle, float reach, int turn, int turns) {
    const float angle = static_cast<float>(turn) * 6.2831853f / static_cast<float>(turns);
    return {middle.x + reach * std::cos(angle), middle.y + reach * std::sin(angle), middle.z};
}

enum class Thing : uint8_t { Other, Seat, Bin, Door, Meter, Crossing, Hydrant, Stand, WallLight, Table, Count };

struct Prop {
    Vec at;
    Thing thing = Thing::Other;
    bool isBusStop = false, isRoadside = false, isHighway = false;
};

// Everything with a known name that is on the map, by where it is.
class Props {
public:
    explicit Props(const std::string& csv) {
        std::ifstream file(csv);
        if (!file) throw std::runtime_error("can't read " + csv);
        for (std::string line; std::getline(file, line);) {
            const size_t start = line.find(",prop_");
            Prop p;
            if (start == std::string::npos || std::sscanf(line.c_str(), "%f,%f,%f", &p.at.x, &p.at.y, &p.at.z) != 3) continue;
            const std::string_view name = std::string_view(line).substr(start + 1, line.find(',', start + 1) - start - 1);
            const auto is = [&](std::initializer_list<std::string_view> words) {
                return std::any_of(words.begin(), words.end(), [&](std::string_view w) { return name.substr(0, 8) == "prop_am_" && name.substr(8, w.size()) == w; });
            };
            p.isBusStop = is({"sign_busstop", "busstop"});
            p.isRoadside = p.isBusStop || is({"firehydrant", "parking_meter", "trafficlight", "sign_crossing_peds", "sign_reg_stop", "sign_reg_speed", "utilitypole"});
            p.isHighway = is({"light_highway_sign", "sign_merge"});
            p.thing = is({"bench_int", "bin_int"}) ? Thing::Other
                      : is({"bench_"})             ? Thing::Seat
                      : is({"bin_"})               ? Thing::Bin
                      : is({"door_com", "door_res"}) ? Thing::Door
                      : is({"parking_meter", "sign_parking_payatmeter"}) ? Thing::Meter
                      : is({"sign_crossing_peds", "trafficlight"}) ? Thing::Crossing
                      : is({"firehydrant"})        ? Thing::Hydrant
                      : p.isBusStop || is({"newsbox", "bikerack", "atm_"}) ? Thing::Stand
                      : is({"walllight"})          ? Thing::WallLight
                      : is({"parasol_"})           ? Thing::Table
                                                   : Thing::Other;
            if (is({"door_com_", "door_res_"})) doors_.push_back(p.at);
            cells_[key(p.at.x, p.at.y)].push_back(p);
            if (p.isBusStop || p.thing == Thing::Meter || p.thing == Thing::Hydrant || p.thing == Thing::Crossing) posts_.push_back(p);
        }
        // Neighbours next to each other, so that their tile is loaded once.
        std::sort(posts_.begin(), posts_.end(), [](const Prop& a, const Prop& b) {
            const auto row = [](Vec p) { return std::tuple(std::floor(p.x / nav::kTile), p.y, p.x, p.z); };
            return row(a.at) < row(b.at);
        });
    }

    // Of shops, offices and homes, without the industrial ones (door_comind). The rooms behind some of them are on the map too.
    const std::vector<Vec>& doors() const { return doors_; }

    // What stands on pavements and nobody can stand in.
    const std::vector<Prop>& posts() const { return posts_; }

    template <class See> void near(Vec at, float reach, See see) const {
        const int n = static_cast<int>(reach / kCell) + 1, i = static_cast<int>(std::floor(at.x / kCell)), j = static_cast<int>(std::floor(at.y / kCell));
        for (int a = i - n; a <= i + n; a++)
            for (int b = j - n; b <= j + n; b++)
                if (const auto found = cells_.find({a, b}); found != cells_.end())
                    for (const Prop& p : found->second)
                        if (flat(p.at, at) <= reach) see(p);
    }

    // Something that stands along streets, but not in a car park.
    bool isByRoadside(Vec at, float reach) const { return isBy(at, reach, 1.5f, [](const Prop& p) { return p.isRoadside; }); }
    bool isByHighway(Vec at, float reach) const { return isBy(at, reach, 30, [](const Prop& p) { return p.isHighway; }); }
    // Nobody waits for a ride beside a hydrant.
    bool isByHydrant(Vec at, float reach) const { return isBy(at, reach, 3, [](const Prop& p) { return p.thing == Thing::Hydrant; }); }

    // How far it is to the nearest thing at the height of a person, or REACH.
    float room(Vec ground, float reach) const {
        float room = reach;
        near(ground, reach, [&](const Prop& p) {
            if (p.thing != Thing::Door && p.at.z > ground.z - 0.6f && p.at.z < ground.z + 1.7f) room = std::min(room, flat(p.at, ground));
        });
        return room;
    }

private:
    static constexpr float kCell = 16;
    template <class Is> bool isBy(Vec at, float reach, float height, Is is) const {
        bool found = false;
        near(at, reach, [&](const Prop& p) { found = found || (is(p) && std::fabs(p.at.z - at.z) < height); });
        return found;
    }
    static std::pair<int, int> key(float x, float y) { return {static_cast<int>(std::floor(x / kCell)), static_cast<int>(std::floor(y / kCell))}; }
    std::map<std::pair<int, int>, std::vector<Prop>> cells_;
    std::vector<Prop> posts_;
    std::vector<Vec> doors_;
};

// The files of the tiles. Some tiles are there twice, the second time for a part of the story: the larger one is the city.
class Atlas {
public:
    explicit Atlas(const std::string& folder) {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(folder)) {
            std::pair<int, int> tile;
            if (entry.path().extension() != ".znv" || !nav::Tile::numberOf(entry.path().string(), tile)) continue;
            auto& [size, path] = files_[tile];
            if (entry.file_size() > size) size = entry.file_size(), path = entry.path().string();
        }
        if (files_.empty()) throw std::runtime_error("no tiles in " + folder);
    }
    std::vector<std::pair<int, int>> numbers() const {
        std::vector<std::pair<int, int>> all;
        for (const auto& [number, file] : files_) all.push_back(number);
        return all;
    }
    const std::string* find(std::pair<int, int> tile) const {
        const auto found = files_.find(tile);
        return found == files_.end() ? nullptr : &found->second.second;
    }

private:
    std::map<std::pair<int, int>, std::pair<uintmax_t, std::string>> files_;
};

// The ground, for one thread. It keeps the last few tiles.
class Ground {
public:
    explicit Ground(const Atlas& atlas) : atlas_(atlas) {}

    // What it returns is good until the next call.
    const nav::Polygon* at(Vec p, float step, float& height) {
        const std::pair<int, int> number{static_cast<int>(std::floor(p.x / nav::kTile)), static_cast<int>(std::floor(p.y / nav::kTile))};
        const nav::Tile* tile = this->tile(number);
        return tile ? tile->groundAt(p.x, p.y, p.z, step, height) : nullptr;
    }

    // Free ground all around, on one level.
    template <class Fits> bool isAround(Vec p, float reach, int turns, Fits fits) {
        constexpr int kRings = 4;
        constexpr float kLevel = 0.45f;
        float height = 0;
        for (int i = kRings; i >= 0; i--)
            for (int turn = 0; turn < (i > 0 ? turns : 1); turn++) {
                const float ring = reach * static_cast<float>(i) / kRings;
                const nav::Polygon* polygon = at(onCircle(p, ring, turn, turns), kLevel, height);
                if (!polygon || !fits(*polygon)) return false;
            }
        return true;
    }

    // Walks from a place, always to the nearest ground next, until DONE says so.
    template <class Done> std::optional<Vec> walk(Vec from, float farthest, float step, Done done) {
        struct Node {
            float way;
            int i, j;
            float z;
            bool operator<(const Node& other) const { return way > other.way; }
        };
        std::priority_queue<Node> open;
        std::set<std::array<int, 3>> seen;
        open.push({0, 0, 0, from.z});
        while (!open.empty()) {
            const Node n = open.top();
            open.pop();
            if (!seen.insert({n.i, n.j, static_cast<int>(std::lround(n.z / 2))}).second) continue;
            const Vec here{from.x + static_cast<float>(n.i) * step, from.y + static_cast<float>(n.j) * step, n.z};
            if (done(here)) return here;
            for (int a = -1; a <= 1; a++)
                for (int b = -1; b <= 1; b++) {
                    const float way = n.way + step * std::hypot(static_cast<float>(a), static_cast<float>(b));
                    float z = 0;
                    if ((a || b) && way <= farthest && at({here.x + static_cast<float>(a) * step, here.y + static_cast<float>(b) * step, here.z}, 0.6f, z)) open.push({way, n.i + a, n.j + b, z});
                }
        }
        return std::nullopt;
    }

    const nav::Tile* tile(std::pair<int, int> number) {
        if (last_ && number == lastNumber_) return last_;
        auto found = tiles_.find(number);
        if (found == tiles_.end()) {
            if (tiles_.size() >= 9) tiles_.clear();
            const std::string* path = atlas_.find(number);
            found = tiles_.emplace(number, path ? std::make_unique<nav::Tile>(*path) : nullptr).first;
        }
        lastNumber_ = number;
        return last_ = found->second.get();
    }

private:
    const Atlas& atlas_;
    std::map<std::pair<int, int>, std::unique_ptr<nav::Tile>> tiles_;
    std::pair<int, int> lastNumber_;
    const nav::Tile* last_ = nullptr;
};

// WORK(ground, i) for each I below COUNT. Each thread has a ground of its own and takes a few neighbours at once, so it seldom loads a tile twice.
template <class Work> void share(const Atlas& atlas, size_t count, Work work) {
    constexpr size_t kStretch = 4;
    std::atomic<size_t> next{0};
    std::vector<std::jthread> threads;
    for (unsigned i = 0; i < std::clamp(std::thread::hardware_concurrency() / 2, 1u, 8u); i++)
        threads.emplace_back([&] {
            Ground ground(atlas);
            for (size_t from; (from = next.fetch_add(kStretch)) < count;)
                for (size_t k = from; k < std::min(count, from + kStretch); k++) work(ground, k);
        });
}
