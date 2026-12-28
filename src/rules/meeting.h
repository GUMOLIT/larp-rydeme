// Driver and customer at the door or on the corner: whoever wants to be met is there, or never comes.
#pragma once
#include <algorithm>
#include <optional>

#include "offer.h"

namespace hotbox {

class Meeting {
public:
    static constexpr double kWaits = 20;

    void begin(const Drop& drop, bool hasPeople) {
        *this = {};
        isHere_ = !hasPeople || drop.presence == Presence::AtTheDoor;
    }

    // The driver wrote or called from the door.
    void announce(double now) {
        if (!isHere_ && !endsAt_) endsAt_ = now + kWaits;
    }

    // TRUE in the moment the driver has waited long enough.
    bool runsOut(double now) {
        if (isOver_ || !endsAt_ || now < *endsAt_) return false;
        return isOver_ = true;
    }

    bool isHere() const { return isHere_; }
    bool isAnnounced() const { return endsAt_.has_value(); }
    bool isOver() const { return isOver_; }
    double secondsLeft(double now) const { return endsAt_ ? std::max(0.0, *endsAt_ - now) : kWaits; }

private:
    std::optional<double> endsAt_;
    bool isHere_ = true, isOver_ = false;
};

}  // namespace hotbox
