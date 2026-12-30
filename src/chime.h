// The sound of a new request: two quick strikes of a mallet, a low note and a high one, played twice and left to ring.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace chime {

inline constexpr int kRate = 44100;
inline constexpr double kSeconds = 1.35;  // with the pause before it comes again

struct Strike {
    double at, hertz, loudness;
};

inline double sound(const Strike& strike, double seconds) {
    constexpr double kTurn = 6.283185307179586, kAttack = 0.012, kFade = 0.13, kBrightFade = 0.05;
    const double t = seconds - strike.at;
    if (t < 0) return 0;
    const double tone = std::sin(kTurn * strike.hertz * t) * std::exp(-t / kFade);
    const double bright = 0.12 * std::sin(kTurn * 4 * strike.hertz * t) * std::exp(-t / kBrightFade);
    return strike.loudness * std::min(1.0, t / kAttack) * (tone + bright);
}

inline std::vector<int16_t> samples() {
    constexpr double kLow = 783.99, kHigh = 1318.51;  // G5 and E6
    constexpr Strike kStrikes[] = {{0, kLow, 0.42},    {0.08, kHigh, 0.5},  {0.31, kLow, 0.4},    {0.39, kHigh, 0.46},
                                   {0.55, kLow, 0.08}, {0.63, kHigh, 0.17}};
    std::vector<int16_t> out(static_cast<size_t>(kRate * kSeconds));
    for (size_t i = 0; i < out.size(); i++) {
        double sum = 0;
        for (const Strike& strike : kStrikes) sum += sound(strike, static_cast<double>(i) / kRate);
        out[i] = static_cast<int16_t>(std::lround(std::clamp(sum, -1.0, 1.0) * 32767));
    }
    return out;
}

// As the bytes of a WAV file.
inline std::string wav() {
    const std::vector<int16_t> sound = samples();
    std::string out;
    const auto number = [&](uint32_t value, int bytes) {
        for (int i = 0; i < bytes; i++) out += static_cast<char>(value >> (8 * i) & 0xFF);
    };
    const uint32_t size = static_cast<uint32_t>(sound.size() * 2);
    out += "RIFF", number(36 + size, 4), out += "WAVEfmt ", number(16, 4), number(1, 2), number(1, 2);
    number(kRate, 4), number(kRate * 2, 4), number(2, 2), number(16, 2), out += "data", number(size, 4);
    for (const int16_t sample : sound) number(static_cast<uint16_t>(sample), 2);
    return out;
}

}  // namespace chime
