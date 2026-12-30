// Plays the start and the end of every ride without the game: the person stands there, the car stops, they walk to it.
//     simulate map.csv <folder with .znv files>
// The places and the choice of rides are the mod's own. The checks are not those of find_places, and they are finer.
#include <mutex>

#include "../../src/rules/ride.h"
#include "world.h"

namespace {

using namespace rydeme;

constexpr int kTurns = 32;  // how many ways to look around

Vec vec(Point p) { return {p.x, p.y, p.z}; }

// Null when all is well.
const char* standsBadly(const Props& props, Ground& ground, Vec p) {
    constexpr float kBody = 0.35f;
    float z = 0;
    const nav::Polygon* under = ground.at(p, 0.5f, z);
    if (!under) return "no ground under the person";
    if (under->isRoad) return "the person stands on the road";
    for (int turn = 0; turn < kTurns; turn++)
        if (!ground.at(onCircle({p.x, p.y, z}, kBody, turn, kTurns), 0.5f, z)) return "something stands in the person's place";
    return props.room(p, 0.55f) < 0.55f ? "a thing stands in the person's place" : nullptr;
}

const char* stopsBadly(Ground& ground, Vec curb) {
    constexpr float kCar = 1.1f;
    float z = 0;
    for (int turn = 0; turn < kTurns; turn++) {
        const nav::Polygon* under = ground.at(onCircle(curb, kCar, turn, kTurns), 0.6f, z);
        if (!under || !under->isRoad) return "the car has no room on the road";
    }
    return nullptr;
}

const char* tryOut(const Props& props, Ground& ground, const Stop& stop) {
    const Vec at = vec(stop.at), curb = vec(stop.curb);
    if (const char* wrong = standsBadly(props, ground, at)) return wrong;
    if (const char* wrong = stopsBadly(ground, curb)) return wrong;
    if (!stop.isNear(stop.curb)) return "the car can't come near enough";
    if (!ground.walk(at, 80, 0.3f, [&](Vec p) { return flat(p, curb) < 0.5f && std::fabs(p.z - curb.z) < 1; })) return "there is no way on foot to the car";
    if (stop.kind != Kind::Pavement) return nullptr;
    if (props.isByHydrant(at, 7.5f)) return "the person stands beside a hydrant";
    int curbs = 0;
    for (int i = -30; i <= 30; i++)
        for (int j = -30; j <= 30; j++) {
            float z = 0;
            const nav::Polygon* under = ground.at({curb.x + static_cast<float>(i) * 0.2f, curb.y + static_cast<float>(j) * 0.2f, curb.z}, 0.8f, z);
            curbs += under && under->isCurb;
        }
    if (curbs < 5 && !props.isByRoadside(curb, 13)) return "this is a car park, not a street";
    return props.isByHighway(at, 90) ? "a highway is right here" : nullptr;
}

const char* nameOf(const Stop& stop) { return stop.kind == Kind::Pavement ? "pavement" : stop.kind == Kind::Door ? "door" : stop.name; }

bool areAllGood(const Props& props, const Atlas& atlas, const std::vector<Stop>& stops) {
    std::atomic<int> failed{0};
    std::mutex talks;
    share(atlas, stops.size(), [&](Ground& ground, size_t i) {
        const char* wrong = tryOut(props, ground, stops[i]);
        if (!wrong) return;
        failed++;
        const std::scoped_lock lock(talks);
        std::printf("(%.1f, %.1f, %.1f), %s: %s\n", stops[i].at.x, stops[i].at.y, stops[i].at.z, nameOf(stops[i]), wrong);
    });
    std::printf("%zu places tried, %d failed\n", stops.size(), failed.load());
    return failed == 0;
}

// Drivers all over the map ask for rides, each from where the last one ended.
void drive(const std::vector<Stop>& stops) {
    constexpr int kDrivers = 500, kRides = 40, kAsks = 5;
    int made = 0, stranded = 0, again = 0;
    std::set<std::pair<float, float>> used;
    for (int driver = 0; driver < kDrivers; driver++) {
        Random random(static_cast<uint64_t>(driver) + 1);
        Market market;
        market.player = stops[static_cast<size_t>(random.below(static_cast<int>(stops.size())))].curb;
        for (int i = 0; i < kRides; i++) {
            Ride ride;
            bool isMade = false;
            for (int asks = 0; asks < kAsks && !isMade; asks++) isMade = makeRide(random, market, ride);
            if (!isMade) {
                stranded++;
                break;
            }
            made++, market.player = ride.dropoff.curb;
            for (const Point end : {ride.pickup.at, ride.dropoff.at}) {
                again += market.recent.has(end), market.recent.add(end);
                used.insert({end.x, end.y});
            }
        }
    }
    std::printf("%d rides made, %zu places used, %d ends near one of the last 30 rides, %d of %d drivers ended where nobody orders\n", made, used.size(), again, stranded, kDrivers);
}

// People put into posts and onto the road on purpose. A check that lets them through is worth nothing.
bool catchesMistakes(const Props& props, const Atlas& atlas) {
    std::atomic<int> posts{0}, postsCaught{0}, roadsCaught{0};
    const std::vector<Prop>& things = props.posts();
    share(atlas, things.size(), [&](Ground& ground, size_t i) {
        posts++, postsCaught += standsBadly(props, ground, things[i].at) != nullptr;
    });
    share(atlas, kPavementCount, [&](Ground& ground, size_t i) { roadsCaught += standsBadly(props, ground, vec(kPavements[i].curb)) != nullptr; });
    std::printf("put on purpose: %d of %d into a post and %d of %d onto the road were caught\n", postsCaught.load(), posts.load(), roadsCaught.load(), kPavementCount);
    return postsCaught == posts && roadsCaught == kPavementCount;
}

}  // namespace

int main(int count, char** words) try {
    if (count != 3) return std::puts("simulate map.csv <tiles>"), 2;
    const Props props(words[1]);
    const Atlas atlas(words[2]);
    std::vector<Stop> stops;
    for (const Spot& s : kPavements) stops.push_back(pavementStop(s));
    for (const Spot& s : kAddresses) stops.push_back(doorStop(s));
    for (const Venue& v : kVenues) stops.push_back(venueStop(v));

    const bool good = areAllGood(props, atlas, stops);
    drive(stops);
    return catchesMistakes(props, atlas) && good ? 0 : 1;
} catch (const std::exception& error) {
    std::fprintf(stderr, "%s\n", error.what());
    return 1;
}
