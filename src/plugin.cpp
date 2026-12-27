// Hotbox: food deliveries for the people of Leonida, as an app on the in-game phone.
#include <windows.h>

#include <string>

#include "build/icon_data.h"
#include "game/buzz.h"
#include "game/errand.h"
#include "game/layout_hook.h"
#include "game/phone_watch.h"
#include "game/publisher.h"
#include "game/record_file.h"
#include "objective.h"
#include "rules/jolt.h"
#include "screen.h"

namespace {

HMODULE g_module = nullptr;
bool g_hooked = false;

struct Settings {
    float wait = configGetFloat("offers", "wait_between_offers", 1);
    bool payIntoBank = configGetBool("pay", "into_bank", TRUE);
    Errand::Wishes errand{configGetBool("world", "guide", TRUE) != FALSE, configGetBool("world", "bag", TRUE) != FALSE,
                          configGetBool("world", "customers", TRUE) != FALSE};
};

void log(const std::string& words) {
    const BOOL kept = modLog(words.c_str());
    (void)kept;
}

class App {
public:
    App() : driver_(GetTickCount64()), errand_(settings_.errand), buzz_(names::name64(kIcon)), file_(g_module) {
        if (!file_.load(driver_.record)) log("The record could not be read. It is kept as .bad, and a new one begins.");
        driver_.waitFactor = std::clamp(static_cast<double>(settings_.wait), 0.05, 20.0);
    }

    bool begin() {
        if (!phone_watch::begin() || !phoneAppAdd(phone::kAppId, names::name64(icon()))) return false;
        publisher_.begin();
        OrderBag::removeForgotten();
        return true;
    }

    void step() {
        if (!measure()) return;
        for (const phone::Message& message : phone_watch::take()) listener_.hear(message, now_);
        for (const phone::Press press : listener_.takePresses()) answer(press);
        world_.bag = errand_.lookAtBag(driver_, world_, player_);
        driver_.tick(world_);
        errand_.follow(driver_, world_, player_);
        if (driver_.hasFood()) driver_.shake(jolts_.feel(ride()));
        else jolts_.forget();
        for (const hotbox::Event event : driver_.takeEvents()) tell(event);
        buzz_.step(now_, PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(player_, FALSE));
        if (settings_.errand.guide) buzz_.objective(hotbox::objective(driver_, world_));
        publisher_.tileFocused(listener_.tileFocused());
        around_.storeStreet = errand_.storeStreet, around_.doorStreet = errand_.doorStreet;
        setDueTime();
        const hotbox::View& view = screen_.paint(driver_, world_, around_, now_);
        publisher_.show(view, screen_.focus(now_));
    }

private:
    // The game ships an icon for a reminder app that its phone doesn't have. Ours takes its place as it is read.
    static constexpr const char* kIcon = "app_icon_reminder";
    static const char* icon() {
        constexpr uint64_t kOffset = 0x7340000;
        constexpr uint32_t kStoredSize = 10180;
        const bool swapped = textureSwapAdd("ttdb_ui.ttpf", kOffset, kStoredSize, sizeof(pages::kIcon), pages::kIcon) > 0;
        return swapped ? kIcon : "app_icon_default";
    }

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
        world_.player = Errand::point(ENTITY::GET_ENTITY_COORDS(player_, TRUE));
        world_.onFoot = !PED::IS_PED_IN_ANY_VEHICLE(player_, FALSE, FALSE, FALSE);
        around_.hour = world_.hour = CLOCK::GET_CLOCK_HOURS();
        around_.minute = CLOCK::GET_CLOCK_MINUTES();
        if (now_ >= nextSlowLook_) {
            nextSlowLook_ = now_ + 1;
            world_.day = today();
            around_.streetHere = street::nameNear(world_.player);
        }
        return true;
    }

    // Once for each order: a time that is worked out again wanders with the rounding of the game's clock.
    void setDueTime() {
        if (driver_.dueAt() == dueAt_) return;
        dueAt_ = driver_.dueAt();
        const double secondsPerMinute = std::max(0.1, CLOCK::GET_MILLISECONDS_PER_GAME_MINUTE() / 1000.0);
        around_.dueMinute = around_.hour * 60 + around_.minute + static_cast<int>(std::lround(driver_.secondsUntilLate(world_) / secondsPerMinute));
    }

    static int today() {
        const int month = CLOCK::GET_CLOCK_MONTH(), year = CLOCK::GET_CLOCK_YEAR();
        return year * 372 + month * 31 + CLOCK::GET_CLOCK_DAY_OF_MONTH();
    }

    hotbox::Jolts::Ride ride() const {
        return {now_, ENTITY::GET_ENTITY_SPEED(player_), !world_.onFoot, PED::IS_PED_RAGDOLL(player_) != FALSE, ENTITY::IS_ENTITY_IN_WATER(player_) != FALSE};
    }

    void answer(phone::Press press) {
        if (press == phone::Press::Opened) buzz_.badge(phone::kAppId, false);
        const auto action = screen_.meaning(press, now_);
        if (!action) return;
        if (*action == hotbox::Action::Directions) errand_.lead(driver_), buzz_.say("The route is on your map.", now_);
        driver_.press(*action, world_);
    }

    void tell(hotbox::Event event) {
        using hotbox::Event;
        const bool looking = listener_.open();
        switch (event) {
            case Event::OfferArrived:
                if (looking) break;
                buzz_.order("New order from " + std::string(driver_.offer().shop().name) + ". Open Hotbox to accept it.", now_);
                buzz_.badge(phone::kAppId, true);
                break;
            case Event::OfferExpired:
                buzz_.clear();
                if (!looking) buzz_.say("You missed an order.", now_);
                break;
            case Event::OfferAccepted: buzz_.clear(); break;
            case Event::OrderReady:
                if (!looking) buzz_.say("The order is ready for pickup.", now_);
                break;
            case Event::Delivered:
                if (hotbox::inPerson(driver_.offer().note().handoff))
                    hudSubtitle((std::string(driver_.offer().who().name) + ": " + thanks(driver_.receipt().stars)).c_str(), 3500);
                break;
            case Event::Deposited: payOut(); break;
            case Event::TooFar: buzz_.say("You're not there yet. Go to the marker.", now_); break;
            case Event::NotOnFoot: buzz_.say("Get out and walk this part.", now_); break;
            case Event::StillCooking: buzz_.say("The kitchen is still working on it.", now_); break;
            case Event::PhotoFirst: buzz_.say("Take a photo of the order first.", now_); break;
            case Event::TakeBagFirst: buzz_.say("Pick up the bag from the table first.", now_); break;
            case Event::PutBagDownFirst: buzz_.say("Put the order down at the front door first.", now_); break;
            case Event::HandBagFirst: buzz_.say("Hand the order to the customer first.", now_); break;
            case Event::NothingToPayOut: buzz_.say("There is nothing to cash out yet.", now_); break;
            case Event::PaidOutToday: buzz_.say("You used Fast Pay today. Try again tomorrow.", now_); break;
            case Event::RemovedFromByTime: buzz_.say("Two declined orders end Earn by Time. You are offline.", now_); break;
            case Event::NoStoresNear: buzz_.say("No restaurants nearby. Drive towards town.", now_); break;
            case Event::WentOnline:
            case Event::OfferDeclined:
            case Event::PickedUp:
            case Event::PhotoTaken:
            case Event::ReachedDoor:
            case Event::Unassigned:
            case Event::WentOffline: break;
        }
        if (!file_.save(driver_.record)) log("The record could not be saved.");
    }

    static const char* thanks(int stars) {
        return stars >= 5 ? "Perfect, thank you! Have a good one." : stars == 4 ? "Thanks. Drive safe." : stars == 3 ? "Oh. There you are." : "I hope that's not mine.";
    }

    void payOut() {
        const int64_t amount = driver_.deposited();
        if ((settings_.payIntoBank && moneyAdd(VH_MONEY_CHECKING, amount)) || moneyAdd(VH_MONEY_WALLET, amount)) return;
        driver_.record.balance += amount * 100;
        log("The game took no money, so it stays in the app.");
    }

    Settings settings_;
    hotbox::Driver driver_;
    hotbox::Screen screen_;
    hotbox::World world_;
    hotbox::Surroundings around_;
    hotbox::Jolts jolts_;
    phone::Listener listener_;
    Publisher publisher_;
    Errand errand_;
    Buzz buzz_;
    RecordFile file_;
    Ped player_;
    int lastTimer_ = 0;
    double now_ = 0, nextSlowLook_ = 0, dueAt_ = 0;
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

void scriptMain() {
    if (!g_hooked && !layout_hook::launcherIsOurs()) {
        log("This is not the game build the app knows (Xbox Series 1.0.2.1), so it stays off.");
        for (;;) scriptWait(60000);
    }
    static App app;
    if (!app.begin()) {
        log("This ViceHook can't add a phone app, so it stays off.");
        for (;;) scriptWait(60000);
    }
    log(std::string("Hotbox is ready. Launcher ") + (layout_hook::launcherDone ? "changed" : "not read yet") + ", home screen " +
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
