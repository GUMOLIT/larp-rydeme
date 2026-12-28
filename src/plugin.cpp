// Hotbox: food deliveries for the people of Leonida, as an app on the in-game phone.
#include <windows.h>

#include <string>

#include "build/icon_data.h"
#include "game/buzz.h"
#include "game/door_photo.h"
#include "game/errand.h"
#include "game/layout_hook.h"
#include "game/phone_watch.h"
#include "game/publisher.h"
#include "game/record_file.h"
#include "game/road_finder.h"
#include "objective.h"
#include "rules/jolt.h"
#include "screen.h"

namespace {

HMODULE g_module = nullptr;
bool g_hooked = false;

struct Settings {
    float wait = configGetFloat("offers", "wait_between_offers", 1);
    float chimeVolume = configGetFloat("offers", "chime_volume", 0.6f);
    bool camera = configGetBool("world", "camera", TRUE) != FALSE;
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
    App() : driver_(GetTickCount64()), errand_(settings_.errand), buzz_(names::name64(kIcon), OrderChime(g_module, settings_.chimeVolume)), file_(g_module) {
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
        photograph();
        for (const hotbox::Event event : driver_.takeEvents()) tell(event);
        announceOffer();
        buzz_.step(now_, PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(player_, FALSE));
        if (settings_.errand.guide) buzz_.objective(hotbox::objective(driver_, world_));
        publisher_.tileFocused(listener_.tileFocused());
        around_.storeStreet = errand_.storeStreet, around_.doorStreet = errand_.doorStreet;
        setDueTime();
        findRoads();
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
        world_.inCar = !world_.onFoot && !PED::IS_PED_ON_ANY_BIKE(player_);
        world_.hasPeople = settings_.errand.customers;
        around_.hour = world_.hour = CLOCK::GET_CLOCK_HOURS();
        around_.minute = CLOCK::GET_CLOCK_MINUTES();
        if (now_ >= nextSlowLook_) {
            nextSlowLook_ = now_ + 1;
            world_.day = today(), world_.weekday = CLOCK::GET_CLOCK_DAY_OF_WEEK();
            around_.streetHere = street::nameNear(world_.player);
        }
        return true;
    }

    // The map needs roads while it can be seen, and an order that comes needs its miles.
    void findRoads() {
        around_.roads = nullptr;
        finder_.step(book_);
        if (!listener_.open() && !driver_.coming()) return;
        for (const hotbox::RoadBook::Ask& ask : book_.update(driver_, world_)) finder_.ask(ask);
        if (const std::optional<float> miles = book_.milesOf(driver_)) driver_.measured(*miles);
        around_.roads = &book_;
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

    // An offer chimes as soon as the player isn't looking at it.
    void announceOffer() {
        const hotbox::Offer* extra = driver_.extra();
        if ((driver_.stage() != hotbox::Page::Offer && !extra) || isAnnounced_ || listener_.open()) return;
        isAnnounced_ = true;
        const std::string store = driver_.asked().shop().name;
        buzz_.order(extra ? "Another order from " + store + " on your way. Open Hotbox to add it." : "New order from " + store + ". Open Hotbox to accept it.", now_);
        buzz_.badge(phone::kAppId, true);
    }

    // The game's own camera takes the photo. Leaving it puts the phone away, and the notice leads back to Hotbox.
    void photograph() {
        if (driver_.stage() != hotbox::Page::AtCustomer) return photo_.end();
        const DoorPhoto::Result result = photo_.step(errand_.bagAt(driver_));
        if (result == DoorPhoto::Result::NoBag) Buzz::hint("The order isn't in the photo. Take another one.");
        if (result == DoorPhoto::Result::Good) driver_.press(hotbox::Action::TakePhoto, world_);
        if (result == DoorPhoto::Result::Good && driver_.photoTaken()) photo_.end();
    }

    void answer(phone::Press press) {
        if (press == phone::Press::Opened) buzz_.badge(phone::kAppId, false);
        const auto action = screen_.meaning(press, now_);
        if (!action) return;
        if (*action == hotbox::Action::Directions) errand_.lead(driver_), Buzz::hint("The route is on your map.");
        if (*action == hotbox::Action::ToHotspot) leadToHotspot();
        if (*action == hotbox::Action::TakePhoto && settings_.camera) return openCamera();
        driver_.press(*action, world_);
    }

    void leadToHotspot() {
        const std::vector<int> hot = hotbox::hotspots(world_.player, world_.hour);
        if (hot.empty() || hotbox::isAtHotspot(world_.player, world_.hour)) return Buzz::hint("You're at a hotspot already.");
        const hotbox::Merchant& shop = hotbox::kMerchants[static_cast<size_t>(hot.front())];
        errand_.leadTo(shop.inside());
        Buzz::hint(std::string("The route to ") + shop.name + " is on your map.");
    }

    void openCamera() {
        if (!driver_.mayPhotograph(world_) || !phone_page::openCamera()) return;
        photo_.begin();
        listener_.leave();
    }

    void tell(hotbox::Event event) {
        using hotbox::Event;
        const bool looking = listener_.open();
        const std::string customer = driver_.offer().who().name;
        switch (event) {
            case Event::AddOnArrived:
            case Event::OfferArrived: isAnnounced_ = false; break;
            case Event::OfferExpired:
                buzz_.clear();
                if (!looking) buzz_.say("You missed an order.", now_);
                break;
            case Event::AddOnGone:
            case Event::OfferAccepted: buzz_.clear(); break;
            case Event::CustomerAnswered:
                if (!looking) buzz_.say(customer + ": " + driver_.chat().lines().back().words, now_);
                break;
            case Event::CustomerNotOut: Buzz::hint(customer + " isn't here yet. Tell them that you are."); break;
            case Event::CustomerNeverCame:
                Buzz::hint(driver_.isKept() ? "Nobody came. Support pays you, and the food is yours." : "Nobody came. Leave the order here and take a photo of it.");
                break;
            case Event::CustomerSaysPin: hudSubtitle((customer + ": My PIN is " + hotbox::spaced(driver_.meeting().pin()) + ".").c_str(), 6000); break;
            case Event::WrongPin: Buzz::hint("That isn't the PIN. Ask again if you missed it."); break;
            case Event::StopDone: buzz_.say("One down. Next: " + customer + ".", now_); break;
            case Event::SupportCancelled: buzz_.say("Support cancelled the ruined order. You keep the base pay.", now_); break;
            case Event::OrderReady:
                if (!looking) buzz_.say("The order is ready for pickup.", now_);
                break;
            case Event::Delivered:
                if (driver_.isHandedOver())
                    hudSubtitle((customer + ": " + thanks(driver_.receipt().stars)).c_str(), 3500);
                break;
            case Event::Deposited: payOut(); break;
            case Event::TooFar: Buzz::hint("You're not there yet. Go to the marker."); break;
            case Event::NotOnFoot: Buzz::hint("Get out and walk this part."); break;
            case Event::StillCooking: Buzz::hint("The kitchen is still working on it."); break;
            case Event::PhotoFirst: Buzz::hint("Take a photo of the order first."); break;
            case Event::StaffTookName: errand_.staffSay(player_, speech::kSure); break;
            case Event::StaffBringIt: errand_.staffSay(player_, speech::kHereYouGo); break;
            case Event::AskStaffFirst: Buzz::hint("Ask the staff for the order first."); break;
            case Event::TakeBagFirst: Buzz::hint("Take the bag at the restaurant first."); break;
            case Event::PutBagDownFirst: Buzz::hint(std::string("Put the order down ") + hotbox::spotWords(driver_.offer().note().spot) + " first."); break;
            case Event::HandBagFirst: Buzz::hint("Hand the order to the customer first."); break;
            case Event::NothingToPayOut: Buzz::hint("There is nothing to cash out yet."); break;
            case Event::PaidOutToday: buzz_.say("You used Fast Pay today. Try again tomorrow.", now_); break;
            case Event::RemovedFromByTime: buzz_.say("Two declined orders end Earn by Time. You now earn by offer.", now_); break;
            case Event::TipAdded: buzz_.say(driver_.lastTip().from + " added " + hotbox::dollars(driver_.lastTip().cents) + " to their tip.", now_); break;
            case Event::RushBegan:
                buzz_.say("It's getting busy. Every delivery pays " + hotbox::dollars(hotbox::peakPayCents(world_.hour)) + " extra right now.", now_);
                break;
            case Event::NoStoresNear: buzz_.say("No restaurants nearby. Drive towards town.", now_); break;
            case Event::PhotoTaken:
                if (!looking) buzz_.say("Photo sent. Complete the delivery in Hotbox.", now_);
                break;
            case Event::WentOnline:
            case Event::OfferDeclined:
            case Event::PickedUp:
            case Event::ReachedDoor:
            case Event::Unassigned:
            case Event::CustomerComesOut:
            case Event::NextOrderBegan:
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
    hotbox::RoadBook book_;
    RoadFinder finder_;
    DoorPhoto photo_;
    bool isAnnounced_ = false;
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
