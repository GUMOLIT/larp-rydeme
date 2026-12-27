// How long the people who live where an order goes put up with the courier: until the order is delivered and they had time to leave.
#pragma once
#include "places.h"

namespace hotbox {

class Welcome {
public:
    struct Moment {
        bool delivers = false, onFoot = false, fights = false;
        Point courier;
        double seconds = 0;
    };

    static constexpr float kYard = 25;

    bool step(const Moment& now, Point orderDoor) {
        if (now.delivers) door_ = orderDoor, until_ = now.seconds + kTimeToLeave;
        const bool welcome = now.seconds < until_ && now.onFoot && !now.fights && flatDistance(now.courier, door_) < kYard;
        if (!welcome) until_ = 0;
        return welcome;
    }

    Point door() const { return door_; }

private:
    static constexpr double kTimeToLeave = 60;
    Point door_;
    double until_ = 0;
};

}  // namespace hotbox
