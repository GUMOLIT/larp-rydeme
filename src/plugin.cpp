// RydeMe Driver: rides for the people of Leonida, as an app on the in-game phone.
#include <windows.h>

#include <string>

#include "game/buzz.h"
#include "game/layout_hook.h"
#include "game/log.h"
#include "game/phone_watch.h"
#include "game/publisher.h"
#include "game/record_file.h"
#include "game/road_finder.h"
#include "game/trip.h"
#include "objective.h"
#include "rules/jolt.h"
#include "screen.h"

namespace {

HMODULE g_module = nullptr;
bool g_hooked = false;

struct Settings {
    float wait = configGetFloat("requests", "wait_between_requests", 1);
    float chimeVolume = configGetFloat("requests", "chime_volume", 0.6f);
    bool payIntoBank = configGetBool("pay", "into_bank", TRUE) != FALSE;
    Trip::Wishes trip{configGetBool("world", "guide", TRUE) != FALSE, configGetBool("world", "passengers", TRUE) != FALSE};
};

class App {
public:
    App() : driver_(GetTickCount64()), trip_(settings_.trip), buzz_(names::name64(kIcon), RideChime(g_module, settings_.chimeVolume)), file_(g_module) {
        if (!file_.load(driver_.record)) log("The record could not be read. It is kept as .bad, and a new one begins.");
        driver_.waitFactor = std::clamp(static_cast<double>(settings_.wait), 0.05, 20.0);
    }

    // Null, or what this ViceHook can't do.
    const char* begin() {
        if (!phone_watch::begin()) return "listen to the phone (at most four mods can at the same time)";
        if (!phoneAppAdd(phone::kAppId, names::name64(kIcon))) return "add a phone app";
        publisher_.begin();
        return nullptr;
    }

    void step() {
        if (!measure()) return;
        for (const phone::Message& message : phone_watch::take()) listener_.hear(message, now_);
        for (const phone::Press press : listener_.takePresses()) answer(press);
        world_.passenger = trip_.look(driver_, world_, car_);
        driver_.tick(world_);
        trip_.follow(driver_, world_, player_, car_);
        if (driver_.onTrip() && !driver_.isLettingOut()) driver_.shake(jolts_.feel(ride()));
        else jolts_.forget();
        for (const rydeme::Event event : driver_.takeEvents()) tell(event);
        announceRequest();
        buzz_.step(now_, PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(player_, FALSE));
        if (settings_.trip.guide) guide();
        publisher_.tileFocused(listener_.tileFocused());
        around_.pickupStreet = trip_.pickupStreet, around_.dropoffStreet = trip_.dropoffStreet;
        setDueTime();
        findRoads();
        const rydeme::View& view = screen_.paint(driver_, world_, around_, now_);
        publisher_.show(view, screen_.focus(now_));
    }

private:
    static constexpr const char* kIcon = "app_icon_taxi";  // the game's own RydeMe logo

    // FALSE while there is no player to speak of: loading, or a black screen.
    bool measure() {
        const int timer = MISC::GET_GAME_TIMER();
        const double passed = (timer - lastTimer_) / 1000.0;
        lastTimer_ = timer;
        if (passed < 0 || passed > 1) publisher_.forget();
        else now_ += passed;
        player_ = PLAYER::PLAYER_PED_ID();
        if (!player_.valid() || !ENTITY::DOES_ENTITY_EXIST(player_) || CAM::IS_SCREEN_FADED_OUT()) return false;
        world_.seconds = now_;
        world_.player = Trip::point(ENTITY::GET_ENTITY_COORDS(player_, TRUE));
        world_.speed = ENTITY::GET_ENTITY_SPEED(player_);
        world_.standing = world_.speed < 0.7f;
        world_.hasPeople = settings_.trip.passengers;
        around_.hour = world_.hour = CLOCK::GET_CLOCK_HOURS();
        around_.minute = CLOCK::GET_CLOCK_MINUTES();
        lookAtCar();
        if (now_ >= nextSlowLook_) {
            nextSlowLook_ = now_ + 1;
            world_.day = today(), world_.weekday = CLOCK::GET_CLOCK_DAY_OF_WEEK();
            world_.wanted = PLAYER::GET_PLAYER_WANTED_LEVEL(player_);
            around_.streetHere = street::nameNear(world_.player);
        }
        return true;
    }

    // Seats only matter at work, and are counted a few times a second.
    void lookAtCar() {
        const bool sits = PED::IS_PED_IN_ANY_VEHICLE(player_, FALSE, FALSE, FALSE) && !PED::IS_PED_ON_ANY_BIKE(player_);
        if (!sits) return car_ = {}, world_.inCar = false, world_.freeSeats = 0, nextSeatLook_ = 0, void();
        if (now_ < nextSeatLook_) return;
        nextSeatLook_ = now_ + 0.25;
        car_ = PED::GET_VEHICLE_PED_IS_USING(player_, FALSE);
        world_.inCar = car::exists(car_) && !VEHICLE::IS_VEHICLE_SEAT_FREE(car_, -1) && VEHICLE::GET_PED_IN_VEHICLE_SEAT(car_, -1) == player_;
        world_.freeSeats = world_.inCar && driver_.online() ? car::freeSeats(car_, player_) : 0;
    }

    // The map needs roads while it can be seen, a request that comes needs its miles, and a passenger watches the way.
    void findRoads() {
        around_.roads = nullptr, world_.roadLeft = 0;
        finder_.step(book_);
        if (!listener_.open() && !driver_.coming() && !driver_.onTrip()) return;
        for (const rydeme::RoadBook::Ask& ask : book_.update(driver_, world_)) finder_.ask(ask);
        if (const auto miles = book_.milesOf(driver_)) driver_.measured(miles->first, miles->second);
        around_.roads = &book_, world_.roadLeft = book_.metresLeft(driver_, world_);
    }

    // Once for each ride: a time that is worked out again wanders with the rounding of the game's clock.
    void setDueTime() {
        if (driver_.dueAt() == dueAt_) return;
        dueAt_ = driver_.dueAt();
        const double secondsPerMinute = std::max(0.1, CLOCK::GET_MILLISECONDS_PER_GAME_MINUTE() / 1000.0);
        around_.dueMinute = around_.hour * 60 + around_.minute + static_cast<int>(std::lround(driver_.secondsUntilLate(world_) / secondsPerMinute));
    }

    // The line of the last job is only taken down once: another mod may show one of its own.
    void guide() { buzz_.objective(rydeme::objective(driver_, world_)); }

    static int today() {
        const int month = CLOCK::GET_CLOCK_MONTH(), year = CLOCK::GET_CLOCK_YEAR();
        return year * 372 + month * 31 + CLOCK::GET_CLOCK_DAY_OF_MONTH();
    }

    rydeme::Jolts::Ride ride() const {
        return {now_, world_.speed, world_.inCar, false, world_.inCar && ENTITY::IS_ENTITY_IN_WATER(car_) != FALSE};
    }

    // A request chimes as soon as the player isn't looking at it.
    void announceRequest() {
        if (driver_.stage() != rydeme::Page::Request || isAnnounced_ || listener_.open()) return;
        isAnnounced_ = true;
        const rydeme::Ride& ride = driver_.ride();
        buzz_.request(std::string(ride.who().name) + " needs a ride, " + rydeme::dollars(ride.pay()) + ". Open RydeMe Driver to accept.", now_);
        buzz_.badge(phone::kAppId, true);
    }

    void answer(phone::Press press) {
        if (press == phone::Press::Opened) buzz_.badge(phone::kAppId, false);
        const auto action = screen_.meaning(press, now_);
        if (!action) return;
        if (*action == rydeme::Action::Directions) trip_.lead(driver_), Buzz::hint("The route is on your map.");
        if (*action == rydeme::Action::ToBusyArea) leadToBusyArea();
        driver_.press(*action, world_);
    }

    void leadToBusyArea() {
        const std::vector<int> busy = rydeme::busyAreas(world_.player, world_.hour);
        if (busy.empty() || rydeme::isAtBusyArea(world_.player, world_.hour)) return Buzz::hint("You're in a busy area already.");
        const rydeme::Venue& venue = rydeme::kVenues[static_cast<size_t>(busy.front())];
        trip_.leadTo(venue.at);
        Buzz::hint(std::string("The route to ") + venue.name + " is on your map.");
    }

    void tell(rydeme::Event event) {
        using rydeme::Event, rydeme::Cue;
        const bool looking = listener_.open();
        const std::string passenger = driver_.ride().who().name;
        switch (event) {
            case Event::RequestArrived:
                isAnnounced_ = false;
                trip_.nameStreets(driver_.ride());
                break;
            case Event::RequestExpired:
                buzz_.clear(), buzz_.badge(phone::kAppId, false);
                if (!looking) buzz_.say("You missed a request.", now_);
                break;
            case Event::RequestAccepted:
            case Event::RequestDeclined: buzz_.clear(); break;
            case Event::PassengerWrote:
                if (!looking) buzz_.say(passenger + ": " + driver_.chat().lines().back().words, now_);
                break;
            case Event::PassengerCancelled: buzz_.say(passenger + " cancelled. You took too long.", now_); break;
            case Event::PassengerNeverCame: buzz_.say("Nobody came. Leave with a " + rydeme::dollars(rydeme::Driver::kNoShowFee) + " fee in the app.", now_); break;
            case Event::PassengerSpoke: {
                const Cue cue = driver_.saidCue();
                Buzz::hint(driver_.said());
                trip_.passengerSays(player_, cue == Cue::Hello ? speech::kHello : cue == Cue::GoodBye ? speech::kThanks : speech::kAnnoyed);
                break;
            }
            case Event::PassengerLost: buzz_.say("The ride is over. Your passenger is gone.", now_); break;
            case Event::TripDone:
            case Event::NoShowPaid:
                if (!looking) buzz_.say(summary(), now_);
                break;
            case Event::NeedsCar: Buzz::hint("Your passenger needs a car. Get in one."); break;
            case Event::NeedsSeat: Buzz::hint("There is no free seat in this car."); break;
            case Event::NobodyNear: buzz_.say("Nobody needs a ride out here. Drive towards town.", now_); break;
            case Event::TooFar: Buzz::hint("You're not there yet. Go to the marker."); break;
            case Event::StopFirst: Buzz::hint("Stop the car first."); break;
            case Event::PassengerNotIn: Buzz::hint(passenger + " isn't in the car."); break;
            case Event::PremiumLocked: Buzz::hint("Premium: " + rydeme::premiumNeeds(driver_.record) + "."); break;
            case Event::Deposited: payOut(); break;
            case Event::NothingToPayOut: Buzz::hint("There is nothing to cash out yet."); break;
            case Event::PaidOutToday: Buzz::hint("You used Instant Pay today. Try again tomorrow."); break;
            case Event::TipAdded: buzz_.say(driver_.lastTip().from + " added a " + rydeme::dollars(driver_.lastTip().cents) + " tip.", now_); break;
            case Event::RushBegan: buzz_.say("Rush hour: fares are up " + rydeme::percent(rydeme::surgeAt(world_.player, world_.hour)) + " right now.", now_); break;
            case Event::WentOnline:
            case Event::WentOffline:
            case Event::ReachedPickup:
            case Event::TripStarted:
            case Event::PassengerWantsOut:
            case Event::RideCancelled: break;
        }
        if (!file_.save(driver_.record)) log("The record could not be saved.");
    }

    std::string summary() const {
        const rydeme::Receipt& paid = driver_.receipt();
        if (paid.isNoShow) return "No-show fee: " + rydeme::dollars(paid.total()) + ".";
        return rydeme::dollars(paid.total()) + (paid.tip ? " with a " + rydeme::dollars(paid.tip) + " tip" : "") + ", " + rydeme::plural(paid.stars, "star", "stars") + ". " + paid.review;
    }

    void payOut() {
        const int64_t amount = driver_.deposited();
        if ((settings_.payIntoBank && moneyAdd(VH_MONEY_CHECKING, amount)) || moneyAdd(VH_MONEY_WALLET, amount)) return;
        driver_.record.balance += amount * 100;
        log("The game took no money, so it stays in the app.");
    }

    Settings settings_;
    rydeme::Driver driver_;
    rydeme::Screen screen_;
    rydeme::World world_;
    rydeme::Surroundings around_;
    rydeme::Jolts jolts_;
    phone::Listener listener_;
    Publisher publisher_;
    Trip trip_;
    rydeme::RoadBook book_;
    RoadFinder finder_;
    bool isAnnounced_ = false;
    Buzz buzz_;
    RecordFile file_;
    Ped player_;
    Entity car_;
    int lastTimer_ = 0;
    double now_ = 0, nextSlowLook_ = 0, nextSeatLook_ = 0, dueAt_ = 0;
};

void reportLayouts() {
    static bool told = false;
    if (told) return;
    const char* launcher = layout_hook::launcherProblem.load();
    const char* home = layout_hook::homeProblem.load();
    const bool settled = (launcher || layout_hook::launcherDone) && (home || launcher || layout_hook::homeDone);
    if (!settled) return;
    told = true;
    if (launcher) log(std::string("The phone's launcher was left as it is: ") + launcher);
    if (home) log(std::string("The phone's home screen was left as it is: ") + home);
    if (layout_hook::homeDone && layout_hook::launcherDone) log("The app is on the phone.");
}

void sleepForGood(const std::string& why) {
    log(why + ", so it stays off.");
    for (;;) scriptWait(60000);
}

void scriptMain() {
    if (!g_hooked && !layout_hook::launcherIsOurs()) sleepForGood("This is not the game build the app knows (Xbox Series 1.0.2.1)");
    static App app;
    if (const char* problem = app.begin()) sleepForGood(std::string("This ViceHook can't ") + problem);
    log(std::string("RydeMe Driver is ready. Launcher ") + (layout_hook::launcherDone ? "changed" : "not read yet") + ", home screen " +
        (layout_hook::homeDone ? "changed" : "not read yet") + ".");
    for (;;) {
        reportLayouts();
        app.step();
        scriptWait(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        g_hooked = layout_hook::install(module);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
    }
    return TRUE;
}
