// The one notice that waits while the player holds the phone. The game would queue them all and show them long after.
#pragma once
#include <optional>
#include <string>
#include <utility>

namespace rydeme {

struct Notice {
    std::string words;
    int milliseconds = 0;
    bool isRequest = false;
};

class NoticeDesk {
public:
    void put(Notice notice, double now) { waiting_ = std::move(notice), since_ = now; }
    void drop() { waiting_.reset(); }
    void dropRequest() {
        if (waiting_ && waiting_->isRequest) drop();
    }

    // The notice to show now. A request waits until it is dropped, other words are old news after a while.
    std::optional<Notice> take(double now, bool holdsPhone) {
        if (waiting_ && !waiting_->isRequest && now - since_ > kOldNews) drop();
        if (holdsPhone) return {};
        return std::exchange(waiting_, std::nullopt);
    }

    // TRUE while the phone the player took out at the sight of a notice still has to show the app.
    bool isAnswer(double now, bool holdsPhone, bool noticeIsUp) {
        if (noticeIsUp) seen_ = now;
        if (!holdsPhone) takenOut_ = -1;
        else if (takenOut_ < 0) takenOut_ = now, answers_ = now - seen_ < kGlance;
        return answers_ = answers_ && holdsPhone && now - takenOut_ < kPatience;
    }
    void answered() { answers_ = false; }

private:
    static constexpr double kOldNews = 20;
    static constexpr double kGlance = 0.5;    // the game takes the notice down as the phone comes out
    static constexpr double kPatience = 4;    // until the phone is in the hand and on its home screen
    std::optional<Notice> waiting_;
    double since_ = 0, seen_ = -kPatience, takenOut_ = -1;
    bool answers_ = false;
};

}  // namespace rydeme
