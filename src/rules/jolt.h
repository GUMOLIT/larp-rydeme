#pragma once
#include <algorithm>

namespace rydeme {

// How much a passenger suffers from the way they are driven. Hard braking is fine; hitting something is not.
class Jolts {
public:
    struct Ride {
        double seconds = 0;
        float speed = 0;  // metres a second
        bool driving = false, fallen = false, swimming = false;
    };

    // The harm since the last call, 0 to 1.
    double feel(const Ride& now) {
        const double step = now.seconds - last_.seconds;
        double harm = 0;
        if (started_ && step > 0 && step < 0.5) {
            const double braking = (last_.speed - now.speed) / std::max(step, 1.0 / 60);
            const double lost = last_.speed - now.speed;
            if (now.driving && last_.driving && lost > 2.5 && braking > kHardestBraking) harm += std::min(0.5, lost * 0.03);
            if (now.fallen && !last_.fallen) harm += 0.2;
            if (now.swimming && !last_.swimming) harm += 0.35;
        }
        last_ = now;
        started_ = true;
        return harm;
    }

    void forget() { started_ = false; }

private:
    static constexpr double kHardestBraking = 35;  // metres a second, each second: tyres can't do that, walls can
    Ride last_;
    bool started_ = false;
};

}  // namespace rydeme
