// Driver and customer at the door or on the corner: whether the customer comes.
#pragma once
#include <algorithm>
#include <optional>

#include "offer.h"

namespace hotbox {

class Meeting {
public:
    static constexpr double kComesAfter = 4, kWaits = 20;

    enum class News { None, ComesOut, NeverCame };

    void begin(const Drop& drop, bool hasPeople) {
        *this = {};
        presence_ = hasPeople ? drop.presence : Presence::AtTheDoor;
        isHere_ = presence_ == Presence::AtTheDoor;
    }

    // The driver wrote or called from the door.
    void announce(double now) {
        if (isHere_ || endsAt_) return;
        endsAt_ = now + (presence_ == Presence::Inside ? kComesAfter : kWaits);
    }

    News step(double now) {
        if (isHere_ || isOver_ || !endsAt_ || now < *endsAt_) return News::None;
        isHere_ = presence_ == Presence::Inside, isOver_ = !isHere_;
        return isHere_ ? News::ComesOut : News::NeverCame;
    }

    bool isHere() const { return isHere_; }
    bool isLate() const { return isHere_ && presence_ == Presence::Inside; }  // came out only after the driver was there
    bool isAnnounced() const { return endsAt_.has_value(); }
    bool isOver() const { return isOver_; }  // the driver waited long enough
    double secondsLeft(double now) const { return endsAt_ ? std::max(0.0, *endsAt_ - now) : kWaits; }

private:
    Presence presence_ = Presence::AtTheDoor;
    std::optional<double> endsAt_;
    bool isHere_ = true, isOver_ = false;
};

}  // namespace hotbox
