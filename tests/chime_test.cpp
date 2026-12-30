#include "../src/chime.h"
#include "check.h"

// How much of the pitch there is in the 40 ms from SECONDS on.
static double heard(double hertz, double seconds) {
    const std::vector<int16_t> sound = chime::samples();
    const size_t from = static_cast<size_t>(seconds * chime::kRate), count = static_cast<size_t>(0.04 * chime::kRate);
    double real = 0, imaginary = 0;
    for (size_t i = 0; i < count; i++) {
        const double turn = 6.283185307179586 * hertz * static_cast<double>(i) / chime::kRate;
        real += sound[from + i] * std::cos(turn), imaginary += sound[from + i] * std::sin(turn);
    }
    return std::hypot(real, imaginary) / static_cast<double>(count) / 32767;
}

TEST("the chime goes from the low note to the high one, twice") {
    for (const double begin : {0.0, 0.31}) {
        CHECK(heard(783.99, begin + 0.02) > 3 * heard(1318.51, begin + 0.02));
        CHECK(heard(1318.51, begin + 0.12) > heard(783.99, begin + 0.12));
    }
}

TEST("the chime is never cut off at the top and ends in silence") {
    const std::vector<int16_t> sound = chime::samples();
    for (const int16_t sample : sound) CHECK(std::abs(sample) < 32000);
    for (size_t i = sound.size() - 100; i < sound.size(); i++) CHECK(std::abs(sound[i]) < 100);
}

TEST("the sound file says how long it is") {
    const std::string file = chime::wav();
    const auto number = [&](size_t at) {
        uint32_t value = 0;
        for (size_t i = 0; i < 4; i++) value |= static_cast<uint32_t>(static_cast<unsigned char>(file[at + i])) << (8 * i);
        return value;
    };
    CHECK(file.starts_with("RIFF") && file.substr(8, 8) == "WAVEfmt ");
    CHECK(number(4) == file.size() - 8 && number(40) == file.size() - 44);
}

int main() { return runTests(); }
