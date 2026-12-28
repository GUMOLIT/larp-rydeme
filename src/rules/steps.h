// The words the rules, the pages and the game side share: where a driver is, what they can do, and what comes of it.
#pragma once
#include <array>
#include <cstdint>
#include <string>

#include "places.h"

namespace hotbox {

enum class Page {
    Home, ChooseMode, Looking, Paused, Offer, ConfirmDecline, ToStore, AtStore, ToCustomer, AtCustomer, ConfirmUnassign,
    Paid, Ended, Earnings, Ratings, History, HelpPage, Messages, PinCode, AddOn,
};

enum class Action {
    GoOnline, ByOffer, ByTime, OpenEarnings, OpenRatings, Accept, Decline, KeepOffer, ReallyDecline, Directions, ArrivedAtStore, AskStaff,
    ConfirmPickup, ArrivedAtCustomer, TakePhoto, CompleteDelivery, Unassign, KeepOrder, ReallyUnassign, KeepDriving, Pause,
    Resume, GoOffline, FastPay, CloseSummary, OpenHistory, RemindOfRush, Back,
    OpenHelp, OpenMessages, SayOnMyWay, SayWaiting, SayHere, AskWhichDoor, CallCustomer, PauseAfter, EnterPin0, EnterPin1, EnterPin2, AskPinAgain,
    AddToRoute, SkipAddOn, DropNext, ToHotspot,
};

enum class Event {
    WentOnline, OfferArrived, OfferExpired, OfferDeclined, OfferAccepted, OrderReady, StaffTookName, StaffBringIt, PickedUp, ReachedDoor, PhotoTaken,
    Delivered, Unassigned, Deposited, TooFar, NotOnFoot, StillCooking, PhotoFirst, TakeBagFirst, AskStaffFirst, PutBagDownFirst, HandBagFirst,
    NothingToPayOut, PaidOutToday, RemovedFromByTime, TipAdded, RushBegan,
    WentOffline, NoStoresNear,
    CustomerWrote, CustomerComesOut, CustomerNeverCame, CustomerNotOut, CustomerSpeaks, WrongPin, StopDone, SupportCancelled,
    AddOnArrived, AddOnGone, NextOrderBegan,
};

// Where the bag of the order is. Unknown: there is no bag in the world, and the app takes the driver's word for it.
enum class Bag { Unknown, Waiting, InHand, InTrunk, OnGround, AtDoor, Given };

struct World {
    double seconds = 0;  // of play, not of the game's clock
    int hour = 12;
    int day = 0, weekday = 0;
    Point player;
    bool onFoot = true;
    bool inCar = false;  // and so welcome at a drive-through
    bool hasPeople = true;  // customers stand at their doors
    Bag bag = Bag::Unknown;
    bool hasMetCustomer = false;  // they stand in front of each other
};

struct Shift {
    int offers = 0, accepted = 0, delivered = 0;
    int64_t earned = 0;
    double startedAt = 0, activeSeconds = 0;
};

// What a customer added after the delivery.
struct LateTip {
    std::string from;
    int cents = 0;
    double at = 0;
};

struct Receipt {
    int basePay = 0, peakPay = 0, tip = 0;
    int stars = 5;
    bool onTime = true;
    int minutes = 0;  // that were paid, for who earns by time
    int drops = 0;
    std::string review;
    int total() const { return basePay + peakPay + tip; }
};

}  // namespace hotbox
