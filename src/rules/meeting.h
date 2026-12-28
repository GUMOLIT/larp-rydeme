// Driver and customer at the door or on the corner: whether the customer comes, and the PIN they say.
#pragma once
#include <algorithm>
#include <array>
#include <optional>
#include <utility>

#include "offer.h"

namespace hotbox {

class Meeting {
public:
    static constexpr double kComesAfter = 4, kWaits = 20;
    static constexpr int kPinChoices = 3;

    enum class News { None, ComesOut, NeverCame, Greets, SaysPin, SaysThanks };

    void begin(const Drop& drop, bool hasPeople) {
        *this = {};
        presence_ = hasPeople ? drop.presence : Presence::AtTheDoor;
        pin_ = drop.pin;
        isHere_ = presence_ == Presence::AtTheDoor;
    }

    // The driver wrote or called from the door.
    void announce(double now) {
        if (isHere_ || endsAt_) return;
        endsAt_ = now + (presence_ == Presence::Inside ? kComesAfter : kWaits);
    }

    // HASMET: they stand in front of each other.
    News step(double now, bool hasMet, bool hasBag) {
        if (!isHere_ && !isOver_ && endsAt_ && now >= *endsAt_) {
            isHere_ = presence_ == Presence::Inside, isOver_ = !isHere_;
            return isHere_ ? News::ComesOut : News::NeverCame;
        }
        if (isHere_ && hasMet && !std::exchange(hasGreeted_, true)) return News::Greets;
        if (!hasBag || std::exchange(hasBag_, true)) return News::None;
        if (needsPin()) return News::SaysPin;
        hasThanked_ = true;
        return News::SaysThanks;
    }

    bool isHere() const { return isHere_; }
    bool isLate() const { return isHere_ && presence_ == Presence::Inside; }  // came out only after the driver was there
    bool isAnnounced() const { return endsAt_.has_value(); }
    bool isOver() const { return isOver_; }  // the driver waited long enough
    double secondsLeft(double now) const { return endsAt_ ? std::max(0.0, *endsAt_ - now) : kWaits; }

    bool owesThanks() const { return isHere_ && !hasThanked_; }

    int pin() const { return pin_; }
    bool needsPin() const { return pin_ && !knowsPin_; }
    const std::array<int, kPinChoices>& choices() const { return choices_; }

    // The right one among others that are easy to mix up with it.
    void shuffle(Random& random) {
        const int right = random.below(kPinChoices);
        for (int i = 0; i < kPinChoices; i++) choices_[static_cast<size_t>(i)] = pin_;
        for (int i = 0; i < kPinChoices; i++) {
            if (i == right) continue;
            const int place = i == (right + 1) % kPinChoices ? 1 : 10;
            const int digit = pin_ / place % 10;
            choices_[static_cast<size_t>(i)] += ((digit + random.between(1, 9)) % 10 - digit) * place;
        }
    }
    bool enterPin(int choice, Random& random) {
        knowsPin_ = choices_[static_cast<size_t>(choice)] == pin_;
        if (!knowsPin_) shuffle(random);
        return knowsPin_;
    }

private:
    Presence presence_ = Presence::AtTheDoor;
    std::optional<double> endsAt_;
    int pin_ = 0;
    std::array<int, kPinChoices> choices_{};
    bool isHere_ = true, isOver_ = false, knowsPin_ = false;
    bool hasGreeted_ = false, hasBag_ = false, hasThanked_ = false;
};

}  // namespace hotbox
