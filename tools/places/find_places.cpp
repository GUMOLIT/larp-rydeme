// Picks where people order a ride, where the car stops for them, and which way they look. The mod only has to use it.
//     find_places map.csv <folder with .znv files> <folder with doors.csv and venues.csv> <folder for the lists>
#include "world.h"

namespace {

struct Place {
    Vec at, curb;
    float facing = 0, room = 0;
};

constexpr int kTurns = 24;  // how many ways to look around
constexpr float kApart = 6, kHouse = 12;  // between two places on a pavement, and at two doors
constexpr float kFromHighway = 95;

// As the lists have it. What is checked is what is written.
Vec written(Vec p) {
    const auto cut = [](float f) { return std::round(f * 100) / 100; };
    return {cut(p.x), cut(p.y), cut(p.z)};
}

float heading(Vec from, Vec to) { return std::atan2(from.x - to.x, to.y - from.y); }
bool isRoad(const nav::Polygon& p) { return p.isRoad; }
bool isPavement(const nav::Polygon& p) { return p.isPavement && !p.isRoad && !p.isCurb; }

bool isNearOther(const std::vector<Place>& places, const Place& place, float apart) {
    return std::any_of(places.begin(), places.end(), [&](const Place& p) { return flat(p.at, place.at) < apart; });
}

// Where the car stops: the first place on the way from here with road on all sides.
std::optional<Vec> curbFor(Ground& ground, Vec from, float farthest) {
    constexpr float kHalfCar = 1.4f, kStep = 0.25f;  // a longer step would get across a fence
    const std::optional<Vec> curb = ground.walk(from, farthest, kStep, [&](Vec p) {
        p = written(p);
        return ground.isAround(p, kHalfCar, kTurns, isRoad) && ground.isAround(p, kHalfCar, 8 * kTurns, isRoad);  // a corner of the curb is narrow
    });
    return curb ? std::optional(written(*curb)) : std::nullopt;
}

// In town there are things of many kinds around. A row of the same counts as a few.
bool isInTown(const Props& props, Vec at) {
    std::array<int, static_cast<size_t>(Thing::Count)> counts{};
    props.near(at, 70, [&](const Prop& p) {
        if (std::fabs(p.at.z - at.z) < 12) counts[static_cast<size_t>(p.thing)]++;
    });
    int kinds = 0, things = 0;
    for (size_t i = 1; i < counts.size(); i++) kinds += counts[i] > 0, things += std::min(counts[i], 6);
    return kinds >= 2 && things >= 5;
}

// A car park is road to the game as well. A street has a curb, or in a small town at least a hydrant or a sign.
bool isStreet(const Props& props, Ground& ground, Vec road) {
    int curbs = 0;
    float z = 0;
    for (int i = -10; i <= 10; i++)
        for (int j = -10; j <= 10; j++) {
            const nav::Polygon* under = ground.at({road.x + static_cast<float>(i) * 0.5f, road.y + static_cast<float>(j) * 0.5f, road.z}, 0.6f, z);
            curbs += under && under->isCurb;
        }
    return curbs >= 9 || props.isByRoadside(road, 12);
}

// The street goes on both ways, with pavement beside it: no corner, no driveway, no end of the pavement.
bool isAlongStreet(Ground& ground, Vec at, Vec curb) {
    const float away = flat(at, curb);
    const Vec along{(at.y - curb.y) / away, (curb.x - at.x) / away, 0};
    float z = 0;
    for (const float way : {-7.f, -3.5f, 3.5f, 7.f}) {
        const nav::Polygon* under = ground.at({at.x + along.x * way, at.y + along.y * way, at.z}, 1.2f, z);
        if (!under || !isPavement(*under)) return false;
        under = ground.at({curb.x + along.x * way, curb.y + along.y * way, curb.z}, 1.2f, z);
        if (!under || !isRoad(*under)) return false;
    }
    return true;
}

// A quick look around, before the way there is searched.
bool isBesideRoad(Ground& ground, Vec at, float farthest) {
    float z = 0;
    for (int turn = 0; turn < 12; turn++)
        for (float away = 1.5f; away <= farthest; away += 1.5f) {
            const nav::Polygon* under = ground.at(onCircle(at, away, turn, 12), 1.2f, z);
            if (under && isRoad(*under)) return true;
        }
    return false;
}

// Where people can wait along the streets of a tile, the roomiest first and none near another.
std::vector<Place> alongStreets(const Props& props, Ground& ground, const nav::Tile& tile) {
    constexpr float kGrid = 2, kLeastRoom = 1.5f, kMostRoom = 5, kBody = 0.8f, kFarthestCurb = 6, kFromHydrant = 8;
    std::vector<Place> free;
    tile.pavement(kGrid, [&](Vec p) {
        const float room = props.room(p, kMostRoom);
        if (room >= kLeastRoom && !props.isByHydrant(p, kFromHydrant)) free.push_back({written(p), {}, 0, room});
    });
    std::stable_sort(free.begin(), free.end(), [](const Place& a, const Place& b) { return a.room > b.room; });
    std::vector<Place> places;
    for (Place& p : free) {
        if (isNearOther(places, p, kApart) || !isBesideRoad(ground, p.at, kFarthestCurb) || !ground.isAround(p.at, kBody, kTurns, isPavement)) continue;
        const std::optional<Vec> curb = curbFor(ground, p.at, kFarthestCurb);
        if (!curb || !isAlongStreet(ground, p.at, *curb) || !isStreet(props, ground, *curb) || props.isByHighway(p.at, kFromHighway) || !isInTown(props, p.at)) continue;
        p.curb = *curb, p.facing = heading(p.at, p.curb);
        places.push_back(p);
    }
    return places;
}

struct Search {
    float reach, farthestCurb;
    bool isOutside = false;  // under the open sky only
};
constexpr Search kAtAddress{2.5f, 60}, kAtVenue{14, 70}, kAtOtherDoor{4, 40, true};

// The nearest free ground to a door, and the street people reach from it on foot.
std::optional<Place> atDoor(const Props& props, Ground& ground, Vec door, const Search& search) {
    constexpr float kRoom = 0.45f, kFromThings = 0.7f;
    const auto fits = [&](const nav::Polygon& g) { return !g.isRoad && !(search.isOutside && g.isCovered); };
    const auto isFree = [&](Vec p) { return props.room(p, kFromThings) >= kFromThings && ground.isAround(p, kRoom, kTurns, fits); };
    std::optional<Place> best;
    const int steps = static_cast<int>(search.reach / 0.5f);
    for (int i = -steps; i <= steps; i++)
        for (int j = -steps; j <= steps; j++) {
            Vec p{door.x + static_cast<float>(i) * 0.5f, door.y + static_cast<float>(j) * 0.5f, door.z};
            if (flat(p, door) > search.reach || (best && flat(best->at, door) <= flat(p, door)) || !ground.at(p, 1.2f, p.z) || !isFree(p)) continue;
            if (!best) best.emplace();
            best->at = written(p);
        }
    if (!best) return std::nullopt;
    const std::optional<Vec> curb = curbFor(ground, best->at, search.farthestCurb);
    // The steps of the search above are long enough to get over a thin wall.
    const auto isAtCar = [&](Vec p) { return flat(p, *curb) < 0.5f && std::fabs(p.z - curb->z) < 1; };
    if (!curb || !ground.walk(best->at, 2 * search.farthestCurb, 0.3f, isAtCar)) return std::nullopt;
    best->curb = *curb;
    return best;
}

using Row = std::vector<std::string>;

std::vector<Row> table(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("can't read " + path);
    std::vector<Row> rows;
    std::string line;
    for (std::getline(file, line); std::getline(file, line);) {
        rows.emplace_back();
        for (size_t from = 0, to = 0; to != std::string::npos; from = to + 1) to = line.find(',', from), rows.back().push_back(line.substr(from, to - from));
    }
    return rows;
}

Vec point(const Row& row, size_t i) { return {std::stof(row[i]), std::stof(row[i + 1]), std::stof(row[i + 2])}; }

std::string text(Vec p) {
    char words[64];
    std::snprintf(words, sizeof(words), "{%.2ff, %.2ff, %.2ff}", p.x, p.y, p.z);
    return words;
}

std::string text(const Place& p) {
    char facing[32];
    std::snprintf(facing, sizeof(facing), ", %.2ff}", p.facing);
    return "{" + text(p.at) + ", " + text(p.curb) + facing;
}

std::vector<Place> findPavements(const Props& props, const Atlas& atlas) {
    const std::vector<std::pair<int, int>> tiles = atlas.numbers();
    std::vector<std::vector<Place>> found(tiles.size());
    share(atlas, tiles.size(), [&](Ground& ground, size_t i) {
        if (const nav::Tile* tile = ground.tile(tiles[i])) found[i] = alongStreets(props, ground, nav::Tile(*tile));  // its own: the ground forgets tiles
    });
    std::vector<Place> chosen;
    for (const std::vector<Place>& places : found)
        for (const Place& p : places)
            if (!isNearOther(chosen, p, kApart)) chosen.push_back(p);
    std::sort(chosen.begin(), chosen.end(), [](const Place& a, const Place& b) { return std::tuple(a.at.x, a.at.y) < std::tuple(b.at.x, b.at.y); });
    return chosen;
}

// The game's own addresses, then the other doors of the map, a house apart.
std::vector<Place> findAddresses(const Props& props, const Atlas& atlas, const std::vector<Row>& listed) {
    const std::vector<Vec>& others = props.doors();
    std::vector<std::optional<Place>> steps(listed.size()), exits(others.size());
    share(atlas, listed.size(), [&](Ground& ground, size_t i) {
        steps[i] = atDoor(props, ground, point(listed[i], 0), kAtAddress);
        if (steps[i]) steps[i]->facing = std::stof(listed[i][3]);
    });
    share(atlas, others.size(), [&](Ground& ground, size_t i) {
        if (props.isByHighway(others[i], kFromHighway)) return;
        const std::optional<Place> exit = atDoor(props, ground, others[i], kAtOtherDoor);
        if (!exit || props.isByHydrant(exit->at, 3)) return;
        exits[i] = exit;
        exits[i]->facing = heading(exit->at, exit->curb);
    });
    std::vector<Place> places;
    for (size_t i = 0; i < listed.size(); i++)
        if (steps[i]) places.push_back(*steps[i]);
        else std::printf("left out: the door at %s, %s, %s\n", listed[i][0].c_str(), listed[i][1].c_str(), listed[i][2].c_str());
    for (const std::optional<Place>& exit : exits)
        if (exit && !isNearOther(places, *exit, kHouse)) places.push_back(*exit);
    return places;
}

void write(const std::string& path, const std::vector<Place>& places) {
    std::ofstream file(path, std::ios::binary);
    for (const Place& p : places) file << text(p) << ",\n";
    std::printf("%s: %zu places\n", path.c_str(), places.size());
}

void writeVenues(const std::string& path, const Props& props, const Atlas& atlas, const std::vector<Row>& venues) {
    std::vector<std::optional<Place>> entrances(venues.size());
    share(atlas, venues.size(), [&](Ground& ground, size_t i) { entrances[i] = atDoor(props, ground, point(venues[i], 2), kAtVenue); });
    std::ofstream file(path, std::ios::binary);
    for (size_t i = 0; i < venues.size(); i++)
        if (entrances[i]) file << "{\"" << venues[i][0] << "\", Crowd::" << venues[i][1] << ", " << text(entrances[i]->at) << ", " << text(entrances[i]->curb) << "},\n";
        else std::printf("left out: %s at %s, %s\n", venues[i][0].c_str(), venues[i][2].c_str(), venues[i][3].c_str());
}

}  // namespace

int main(int count, char** words) try {
    if (count != 5) return std::puts("find_places map.csv <tiles> <doors and venues> <out>"), 2;
    const Props props(words[1]);
    const Atlas atlas(words[2]);
    const std::string from = words[3], to = words[4];
    write(to + "/addresses.inc", findAddresses(props, atlas, table(from + "/doors.csv")));
    writeVenues(to + "/venues.inc", props, atlas, table(from + "/venues.csv"));
    write(to + "/pavements.inc", findPavements(props, atlas));
} catch (const std::exception& error) {
    std::fprintf(stderr, "%s\n", error.what());
    return 1;
}
