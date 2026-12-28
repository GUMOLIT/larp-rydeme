// The delivery out in the world: the marker and the route, the bag at the counter or the drive-through, and the customer.
#pragma once
#include <optional>
#include <string>

#include "sdk/inc/natives.h"
#include "../names.h"
#include "../rules/driver.h"
#include "../rules/welcome.h"
#include "counter.h"
#include "customer.h"
#include "neighbours.h"
#include "order_bag.h"
#include "prompt.h"
#include "route.h"
#include "staff.h"
#include "street.h"

class Errand {
public:
    struct Wishes {
        bool guide = true, bag = true, customers = true;
    };

    explicit Errand(Wishes wishes) : wishes_(wishes) {}

    std::string storeStreet, doorStreet;

    static Vector3 vec(hotbox::Point p) { return {p.x, p.y, p.z}; }
    static hotbox::Point point(Vector3 v) { return {v.x, v.y, v.z}; }

    // Where the bag is now, for the rules.
    hotbox::Bag lookAtBag(const hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        if (!driver.hasOrder() || !wishes_.bag || bagRefused_ || leg_ == Leg::None) return hotbox::Bag::Unknown;
        return leg_ == Leg::Store ? lookInStore(driver, world, player) : lookOnTheWay(driver, world, player);
    }

    // The bag, or the door when there is none in the world.
    Vector3 bagAt(const hotbox::Driver& driver) const { return bag_.isSomewhere() ? bag_.at() : vec(driver.offer().door); }

    void follow(hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        const Leg leg = driver.hasFood() ? Leg::Door : driver.hasOrder() ? Leg::Store : Leg::None;
        const bool isNextStop = leg == Leg::Door && leg_ == Leg::Door && driver.offer().drops() < stopsLeft_;
        if (isNextStop) bag_.letGo();
        if (leg != leg_ || isNextStop) begin(leg, driver), stopsLeft_ = driver.offer().drops(), isBagDue_ = isNextStop && !bagRefused_;
        // Two orders are carried as one, and the second bag comes to hand as the first one is delivered.
        if (isBagDue_ && world.onFoot && !PED::IS_PED_RUNNING_MOBILE_PHONE_TASK(player, FALSE)) isBagDue_ = false, takeNextBag(player);
        greetNeighbours(driver, world, player);
        if (leg == Leg::None) {
            if (leadsTo_ && flatDistance(world.player, *leadsTo_) < kThere) route_.end(), leadsTo_.reset();
            return;
        }
        if (leg == Leg::Store) return visitStore(driver, world, player);
        findDoor(driver, world);
        followBag(driver, world);
        meet(driver, world, player);
    }

    void staffSay(Ped player, uint32_t occasion) const { staff_.say(player, occasion); }

    hotbox::Point bagAt() const { return point(bag_.at()); }

    // Without an order: the way to a place, until the driver is there.
    void leadTo(hotbox::Point place) { route_.begin(vec(place)), leadsTo_ = place; }

    void lead(const hotbox::Driver& driver) {
        hotbox::Point target;
        if (driver.target(target)) route_.begin(vec(target));
    }

private:
    enum class Leg { None, Store, Door };
    static constexpr float kLookFrom = 140;     // the ground this near is loaded
    static constexpr float kMayMove = 45;       // a better place on a corner is at most this far from the one on the map
    static constexpr float kDoorstep = 2.5f;    // a front door stays where it is
    static constexpr float kCustomerFrom = kLookFrom, kSeen = 45, kStillComes = 20;
    static constexpr float kSeesCounter = 12, kAcrossCounter = 3.4f;
    static constexpr double kSearchSeconds = 8;
    static constexpr float kLeftBehind = 12, kThere = 40;

    void begin(Leg leg, const hotbox::Driver& driver) {
        if (marker_) mapMarkerRemove(marker_), marker_ = 0;
        customer_.leave();
        if (leg != Leg::Door) {
            if (leg_ == Leg::Door) bag_.letGo();
            else bag_.remove();
        }
        if (leg == Leg::None) route_.end(), OrderBag::nameAsUsual();
        else OrderBag::nameAfter(driver.offer().who().name), bag_.lookLike(hotbox::bagOf(driver.offer().shop().name));
        leg_ = leg;
        leadsTo_.reset();
        placed_ = bagRefused_ = bagIsBehind_ = false;
        isGreeted_ = isHeldOut_ = false;
        nextLookAt_ = 0;
        searchEnds_ = asksUntil_ = 0;
        for (Prompt* line : {&ask_, &take_, &give_, &askInCar_, &takeInCar_}) line->hide();
        hotbox::Point target;
        if (!driver.target(target)) return;
        storeStreet.clear(), doorStreet.clear();
        nameStreets(driver);
        constexpr uint32_t kLabel = names::joaat("larphotbox_marker");
        textLabelSet(kLabel, leg == Leg::Store ? driver.offer().shop().name : driver.offer().who().name);
        marker_ = mapMarkerAdd(vec(target), VH_MARKER_OBJECTIVE);
        if (marker_) mapMarkerName(marker_, kLabel);
        if (wishes_.guide) lead(driver);
    }

    // The game may not know the roads far away yet, so an unnamed street is asked for again on arrival.
    void nameStreets(const hotbox::Driver& driver) {
        if (storeStreet.empty()) storeStreet = street::nameNear(driver.offer().store);
        if (doorStreet.empty()) doorStreet = driver.offer().onCorner() ? street::cornerNear(driver.offer().door) : street::nameNear(driver.offer().door);
    }

    // A driver in a car is led to the speaker of the drive-through and then to its window, one on foot to the counter.
    void visitStore(hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        const hotbox::Merchant& shop = driver.offer().shop();
        if (driver.usesDriveThrough(world)) return driveThrough(driver, world, player);
        askInCar_.hide();
        moveTarget(driver, shop.inside());
        const bool isAtCounter = world.onFoot && flatDistance(world.player, shop.counter.staff) < kAcrossCounter;
        if (!driver.mustAsk(world) || !isAtCounter) return ask_.hide();
        const bool isStaffed = staff_.find(shop.counter, player);
        if (isStaffed && !isGreeted_) isGreeted_ = true, staff_.say(player, speech::kWhatCanIGet);
        if (asksUntil_ == 0) asksUntil_ = world.seconds + kSearchSeconds;
        const bool isNobodyThere = !isStaffed && world.seconds > asksUntil_;
        if (ask_.offer(staff_.ped(), isStaffed) || isNobodyThere) driver.press(hotbox::Action::AskStaff, world);
    }

    // As the game's own customers do: order at the speaker, collect at the window.
    void driveThrough(hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        const hotbox::Merchant& shop = driver.offer().shop();
        const bool isAsked = driver.stage() == hotbox::Page::AtStore && !driver.mustAsk(world);
        moveTarget(driver, isAsked ? shop.lane() : shop.speaker);
        ask_.hide();
        const bool isAtSpeaker = flatDistance(world.player, shop.speaker) < hotbox::Merchant::kAtSpeaker;
        if (askInCar_.offer(driver.mustAsk(world) && isAtSpeaker && isStanding(player))) {
            staff_.find(shop.window, player);
            driver.press(hotbox::Action::AskStaff, world);
        }
    }

    void moveTarget(hotbox::Driver& driver, hotbox::Point to) {
        hotbox::Point now;
        if (driver.target(now) && flatDistance(now, to) < 0.1f) return;
        driver.placeTarget(to);
        if (marker_) mapMarkerMove(marker_, vec(to));
        if (wishes_.guide) lead(driver);
    }

    // The map only says about where it is. Near it the game knows where a person can stand.
    void findDoor(hotbox::Driver& driver, const hotbox::World& world) {
        const hotbox::Point target = driver.offer().door;
        if (placed_ || world.seconds < nextLookAt_ || flatDistance(world.player, target) > kLookFrom) return;
        nextLookAt_ = world.seconds + 1;
        nameStreets(driver);
        const bool isDoor = !driver.offer().onCorner();
        Vector3 found;
        const bool safe = PATHFIND::GET_SAFE_COORD_FOR_PED(vec(target), !isDoor, reinterpret_cast<Any>(&found), 0);
        const bool isBetter = safe && flatDistance(point(found), target) <= (isDoor ? kDoorstep : kMayMove) && std::fabs(found.z - target.z) < (isDoor ? 2.f : 12.f);
        if (!isBetter && !isDoor) return;
        placed_ = true;
        if (isBetter) moveTarget(driver, point(found));
    }

    hotbox::Bag lookInStore(const hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        const hotbox::Merchant& shop = driver.offer().shop();
        const bool isReady = driver.stage() == hotbox::Page::AtStore && driver.orderReady();
        const bool isOnCounter = isReady && driver.isHandedOut();
        if (driver.usesDriveThrough(world) != isForCar_) moveBag();
        const bool isAtWindow = driver.isBroughtToWindow(world) && flatDistance(world.player, shop.lane()) < hotbox::Merchant::kAtWindow;
        if (isAtWindow && !bag_.isSomewhere()) holdOut(shop.window, player);
        if (takeInCar_.offer(isAtWindow && isStanding(player) && bag_.look(player) == hotbox::Bag::Waiting)) bag_.giveToCourier(player);
        if (isOnCounter && !bag_.isSomewhere()) bringOut(driver.offer(), world, player);
        if (take_.offer(staff_.ped(), isHeldOut_ && bag_.look(player) == hotbox::Bag::Waiting && flatDistance(world.player, shop.counter.staff) < kAcrossCounter)) bag_.giveToCourier(player);
        if (!isReady || bagRefused_) return hotbox::Bag::Unknown;
        return bag_.isSomewhere() ? bag_.look(player) : hotbox::Bag::Waiting;
    }

    hotbox::Bag lookOnTheWay(const hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        const hotbox::Bag where = bag_.look(player);
        if (isBagDue_) return hotbox::Bag::InHand;
        if (!bag_.isSomewhere()) {
            if (world.onFoot) bagRefused_ = !bag_.stand(inFrontOf(player), hotbox::Bag::OnGround);
            return hotbox::Bag::Unknown;
        }
        return where == hotbox::Bag::OnGround && isAtDoor(driver) ? hotbox::Bag::AtDoor : where;
    }

    // Who was asked holds the bag out, otherwise it waits on the counter. The room is only there once the driver is close.
    void bringOut(const hotbox::Offer& order, const hotbox::World& world, Ped player) {
        const hotbox::Station& counter = order.shop().counter;
        if (!world.onFoot || world.seconds < nextLookAt_ || flatDistance(world.player, order.shop().inside()) > kSeesCounter) return;
        nextLookAt_ = world.seconds + 0.5;
        if (order.askStaff && staff_.find(counter, player)) return holdOut(counter, player);
        if (searchEnds_ == 0) searchEnds_ = world.seconds + kSearchSeconds;
        if (const auto place = counter::freePlace(counter, player)) bagRefused_ = !bag_.stand(*place, hotbox::Bag::Waiting);
        else bagRefused_ = world.seconds > searchEnds_;
    }

    // The driver who asked at the speaker and then walks in finds the bag at the counter, and the other way round.
    void moveBag() {
        isForCar_ = !isForCar_;
        bag_.remove();
        isHeldOut_ = false;
    }

    // Whoever stands there has the bag in their hand; at an empty place it waits for the driver.
    void holdOut(const hotbox::Station& place, Ped player) {
        isHeldOut_ = bag_.stand(vec(place.ahead(0.5f)), hotbox::Bag::Waiting);
        if (isHeldOut_ && staff_.find(place, player)) bag_.giveToStaff(staff_.ped());
        bagRefused_ = !isHeldOut_;
    }

    void takeNextBag(Ped player) {
        if (!wishes_.bag) return;
        bagRefused_ = !bag_.stand(inFrontOf(player), hotbox::Bag::OnGround);
        if (!bagRefused_) bag_.giveToCourier(player);
    }

    static bool isStanding(Ped driver) {
        constexpr float kStanding = 0.8f;
        return ENTITY::GET_ENTITY_SPEED(PED::GET_VEHICLE_PED_IS_USING(driver, FALSE)) < kStanding;
    }

    static Vector3 inFrontOf(Ped player) {
        const float facing = ENTITY::GET_ENTITY_HEADING(player);
        Vector3 at = ENTITY::GET_ENTITY_COORDS(player, TRUE);
        at.x -= std::sin(facing) * 0.9f, at.y += std::cos(facing) * 0.9f;
        return at;
    }

    bool isAtDoor(const hotbox::Driver& driver) const {
        const Vector3 at = bag_.at();
        return flatDistance(point(at), driver.offer().doorway) < hotbox::kLeftAtDoor && std::fabs(at.z - driver.offer().door.z) < 2.5f;
    }

    // An order left on the way is the next place to go to.
    void followBag(const hotbox::Driver& driver, const hotbox::World& world) {
        const bool behind = world.bag == hotbox::Bag::OnGround && flatDistance(world.player, point(bag_.at())) > (bagIsBehind_ ? 3 : kLeftBehind);
        if (behind == bagIsBehind_ || !marker_) return;
        bagIsBehind_ = behind;
        const Vector3 to = behind ? bag_.at() : vec(driver.offer().door);
        mapMarkerMove(marker_, to);
        if (wishes_.guide) route_.begin(to);
    }

    // Nobody sees the customer appear: they stand there from afar. After a jump close to the door they come unseen, or late.
    static bool mayAppear(hotbox::Point door, const hotbox::World& world) {
        const float away = flatDistance(world.player, door);
        return away < kCustomerFrom && (away > kSeen || away < kStillComes || !CAM::IS_SPHERE_VISIBLE(vec(door), 1.5f));
    }

    void meet(const hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        if (!wishes_.customers || !placed_ || !driver.isCustomerHere()) return give_.hide();
        if (mayAppear(driver.offer().door, world)) customer_.come(driver.offer(), vec(driver.offer().door));
        const bool canGive = world.bag == hotbox::Bag::InHand && world.onFoot && driver.stage() == hotbox::Page::AtCustomer;
        if (give_.offer(customer_.ped(), canGive && customer_.isWithReachOf(player))) bag_.giveToCustomer(customer_.ped()), customer_.take(player, world.seconds <= driver.dueAt() && !driver.isRuined());
        else customer_.lookOutFor(player, world.seconds);
    }

    void greetNeighbours(const hotbox::Driver& driver, const hotbox::World& world, Ped player) {
        const bool fights = PED::IS_PED_IN_MELEE_COMBAT(player) || PED::IS_PED_SHOOTING(player);
        if (welcome_.step({leg_ == Leg::Door, world.onFoot, fights, world.player, world.seconds}, driver.offer().door))
            neighbours_.letIn(player, vec(welcome_.door()), world.seconds);
        else neighbours_.asUsual();
    }

    Wishes wishes_;
    Route route_;
    std::optional<hotbox::Point> leadsTo_;
    Leg leg_ = Leg::None;
    int marker_ = 0, stopsLeft_ = 0;
    bool placed_ = false, bagRefused_ = false, bagIsBehind_ = false, isGreeted_ = false, isHeldOut_ = false, isForCar_ = false, isBagDue_ = false;
    double nextLookAt_ = 0, searchEnds_ = 0, asksUntil_ = 0;
    OrderBag bag_;
    Staff staff_;
    CustomerPed customer_;
    Neighbours neighbours_;
    hotbox::Welcome welcome_;
    Prompt give_{"larphotbox_give", "Hand Over", Prompt::kForPeople};
    Prompt ask_{"larphotbox_ask", "Ask for Order", Prompt::kForStaff};
    Prompt take_{"larphotbox_take", "Take Order", Prompt::kForStaff};
    Prompt askInCar_{"larphotbox_ask", "Ask for Order", Prompt::kForStaff, Prompt::Shown::InVehicle};
    Prompt takeInCar_{"larphotbox_take", "Take Order", Prompt::kForStaff, Prompt::Shown::InVehicle};
};
