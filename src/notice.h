// The one notice that waits while the player holds the phone. The game would queue them all and show them long after.
#pragma once
#include <optional>
#include <string>
#include <utility>

namespace hotbox {

struct Notice {
    std::string words;
    int milliseconds = 0;
    bool isOrder = false;
};

class NoticeDesk {
public:
    void put(Notice notice, double now) { waiting_ = std::move(notice), since_ = now; }
    void drop() { waiting_.reset(); }
    void dropOrder() {
        if (waiting_ && waiting_->isOrder) drop();
    }

    // The notice to show now. An order waits until it is dropped, other words are old news after a while.
    std::optional<Notice> take(double now, bool holdsPhone) {
        if (waiting_ && !waiting_->isOrder && now - since_ > kOldNews) drop();
        if (holdsPhone) return {};
        return std::exchange(waiting_, std::nullopt);
    }

private:
    static constexpr double kOldNews = 20;
    std::optional<Notice> waiting_;
    double since_ = 0;
};

}  // namespace hotbox
