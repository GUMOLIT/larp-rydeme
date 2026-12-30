// The words the rules, the pages and the game side share: where a driver is, what they can do, and what comes of it.
#pragma once
#include <cstdint>
#include <string>

#include "places.h"

namespace rydeme {

enum class Page {
    Home, ChooseProduct, Looking, Paused, Request, ConfirmDecline, ToPickup, AtPickup, OnTrip, ConfirmCancel,
    Paid, Ended, Earnings, Ratings, History, HelpPage, Messages,
};

enum class Action {
    GoOnline, Standard, Premium, OpenEarnings, OpenRatings, OpenHistory, OpenHelp, OpenMessages, Accept, Decline, KeepRequest, ReallyDecline,
    Directions, StartTrip, EndTrip, NoShow, Cancel, KeepRide, ReallyCancel, KeepDriving, Pause, PauseAfter, Resume, GoOffline,
    InstantPay, CloseSummary, RemindOfRush, ToBusyArea, SayOnMyWay, SayHere, AskWhere, CallPassenger, Back,
};

enum class Event {
    WentOnline, WentOffline, RequestArrived, RequestExpired, RequestDeclined, RequestAccepted, NobodyNear,
    ReachedPickup, PassengerWrote, PassengerCancelled, PassengerNeverCame, NoShowPaid, NeedsCar, NeedsSeat, TripStarted,
    PassengerSpoke, PassengerWantsOut, PassengerLost, TripDone,
    RideCancelled, TooFar, StopFirst, PassengerNotIn, PremiumLocked, Deposited, NothingToPayOut, PaidOutToday, TipAdded, RushBegan,
};

// Where the passenger is. Unknown: there is nobody in the world, and the app takes the driver's word for it.
enum class Seat { Unknown, NotHere, Waiting, Boarding, Inside, Leaving, Out, Lost };

struct World {
    double seconds = 0;  // of play, not of the game's clock
    int hour = 12;
    int day = 0, weekday = 0;
    Point player;
    bool inCar = false;     // at the wheel of something with doors
    bool standing = false;  // and it doesn't move
    int freeSeats = 0;      // beside and behind the driver
    float speed = 0;        // metres a second
    int wanted = 0;         // stars
    bool hasPeople = true;
    Seat passenger = Seat::Unknown;
    float roadLeft = 0;  // metres to the end of the trip, 0 while nobody knows the way
};

struct Shift {
    int requests = 0, accepted = 0, trips = 0;
    int64_t earned = 0;
    double startedAt = 0, activeSeconds = 0;
};

// What a passenger added after the trip.
struct LateTip {
    std::string from;
    int cents = 0;
    double at = 0;
};

struct Receipt {
    int fare = 0, surge = 0, tip = 0;
    int stars = 5;
    bool isCutShort = false, isNoShow = false;
    float miles = 0;
    std::string review;
    int total() const { return fare + surge + tip; }
};

}  // namespace rydeme
