// What a driver and a customer write to each other, and how a customer who is called or written to answers.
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

    // TRUE when an answer has come.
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
        const auto one = [&](std::initializer_list<const char*> of) { return std::string(of.begin()[random.below(static_cast<int>(of.size()))]); };
        if (who.presence == Presence::Away) return topic == Topic::Call ? "No answer." : "";
        switch (topic) {
            case Topic::OnMyWay: return one({"OK!", "Finally. I ate a candle.", "Drive safe. But fast."});
            case Topic::StillWaiting: return one({"No rush. I had a snack.", "Take your time. I'm not going anywhere.", "OK. Not great, but OK."});
            case Topic::WhichDoor:
                if (who.onCorner()) return "No entrance. The corner. I'm waving.";
                return who.note().spot == Spot::BackDoor ? "The back door. Walk around the house." : "The front door. Big flat thing with a handle.";
            default: break;
        }
        if (!who.note().inPerson) return "Just leave it there, thanks!";
        if (who.presence == Presence::Inside) return one({"Coming out!", "Two seconds. Pants.", "Oh! On my way out."});
        return one({"I'm right here.", "I can see you!", "Yes. Look up."});
    }

    void add(ChatLine line) {
        lines_.push_back(std::move(line));
        if (lines_.size() > kLinesKept) lines_.erase(lines_.begin());
    }

    std::vector<ChatLine> lines_;
    std::optional<Answer> answer_;
};

}  // namespace hotbox
