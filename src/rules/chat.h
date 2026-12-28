// What a driver and a customer write and say to each other.
#pragma once
#include <optional>
#include <string>
#include <vector>

#include "offer.h"

namespace hotbox {

enum class Topic { OnMyWay, StillWaiting, Here, WhichDoor, Call };

inline const char* wordsOn(Topic topic) {
    switch (topic) {
        case Topic::OnMyWay: return "On my way!";
        case Topic::StillWaiting: return "Still waiting for the kitchen. Sorry!";
        case Topic::Here: return "I'm here with your order.";
        case Topic::WhichDoor: return "Which entrance is it?";
        default: return "You called.";
    }
}

// A PIN as people say it: digit by digit.
inline std::string spaced(int pin) {
    std::string out;
    for (const char digit : std::to_string(pin)) out += (out.empty() ? "" : " ") + std::string(1, digit);
    return out;
}

// What the customer says out loud.
inline std::string spoken(const Drop& by, Cue cue, Random& random) {
    std::string words = lineOf(by.who().voice, cue, random);
    if (const size_t mark = words.find(kPinMark); mark != std::string::npos) words.replace(mark, std::char_traits<char>::length(kPinMark), spaced(by.pin));
    return by.who().name + (": " + words);
}

struct ChatLine {
    bool isMine = false;
    std::string words;
};

class Chat {
public:
    static constexpr size_t kLinesKept = 4;

    void begin() { lines_.clear(), answer_.reset(); }

    void write(Topic topic, const Drop& to, Random& random, double now) {
        add({true, wordsOn(topic)});
        answer_ = Answer{now + random.between(1.5, 4.0), answerOn(topic, to, random)};
    }

    // The customer writes of their own accord, unless they are about to answer.
    void hear(Cue cue, const Drop& from, Random& random, double at) {
        if (!answer_ && from.presence != Presence::Away) answer_ = Answer{at, lineOf(from.who().voice, cue, random)};
    }

    // TRUE when a line of the customer has come.
    bool step(double now) {
        if (!answer_ || now < answer_->at) return false;
        const std::string words = answer_->words;
        answer_.reset();
        if (!words.empty()) add({false, words});
        return !words.empty();
    }

    const std::vector<ChatLine>& lines() const { return lines_; }

private:
    struct Answer {
        double at;
        std::string words;
    };

    static std::string answerOn(Topic topic, const Drop& who, Random& random) {
        if (who.presence == Presence::Away) return topic == Topic::Call ? "No answer." : "";
        return lineOf(who.who().voice, cueFor(topic, who), random);
    }
    static Cue cueFor(Topic topic, const Drop& who) {
        switch (topic) {
            case Topic::OnMyWay: return Cue::OnMyWay;
            case Topic::StillWaiting: return Cue::StillWaiting;
            case Topic::WhichDoor: return who.onCorner() ? Cue::Corner : who.note().spot == Spot::BackDoor ? Cue::BackDoor : Cue::FrontDoor;
            default: break;
        }
        if (!who.note().inPerson) return Cue::HereLeave;
        return who.presence == Presence::Inside ? Cue::HereComing : Cue::HereWaiting;
    }

    void add(ChatLine line) {
        lines_.push_back(std::move(line));
        if (lines_.size() > kLinesKept) lines_.erase(lines_.begin());
    }

    std::vector<ChatLine> lines_;
    std::optional<Answer> answer_;
};

}  // namespace hotbox
