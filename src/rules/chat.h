// What a driver and a passenger write to each other before the ride.
#pragma once
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "ride.h"

namespace rydeme {

enum class Topic { OnMyWay, Here, Where, Call };

inline const char* wordsOn(Topic topic) {
    switch (topic) {
        case Topic::OnMyWay: return "On my way!";
        case Topic::Here: return "I'm at the pickup.";
        case Topic::Where: return "Where are you exactly?";
        default: return "You called.";
    }
}

struct ChatLine {
    bool isMine = false;
    std::string words;
};

class Chat {
public:
    static constexpr size_t kLinesKept = 4;

    void begin() { lines_.clear(), answer_.reset(); }

    void write(Topic topic, const Ride& ride, Random& random, double now) {
        add({true, wordsOn(topic)});
        std::string words = topic == Topic::Call ? "No answer." : "";
        if (ride.comes) words = lineOf(ride.who().voice, topic == Topic::OnMyWay ? Cue::OnMyWay : topic == Topic::Where ? Cue::Where : Cue::Here, random);
        answer_ = Answer{now + random.between(1.5, 4.0), std::move(words)};
    }

    // The passenger writes of their own accord, unless they are about to answer. Who isn't coming doesn't.
    void hear(Cue cue, const Ride& ride, Random& random, double at) {
        if (!answer_ && ride.comes) answer_ = Answer{at, lineOf(ride.who().voice, cue, random)};
    }

    // TRUE when a line of the passenger has come.
    bool step(double now) {
        if (!answer_ || now < answer_->at) return false;
        const std::string words = std::exchange(answer_, std::nullopt)->words;
        if (!words.empty()) add({false, words});
        return !words.empty();
    }

    const std::vector<ChatLine>& lines() const { return lines_; }

private:
    struct Answer {
        double at;
        std::string words;
    };

    void add(ChatLine line) {
        lines_.push_back(std::move(line));
        if (lines_.size() > kLinesKept) lines_.erase(lines_.begin());
    }

    std::vector<ChatLine> lines_;
    std::optional<Answer> answer_;
};

}  // namespace rydeme
