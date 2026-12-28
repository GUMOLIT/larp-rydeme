#pragma once
#include <algorithm>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace hotbox {

// The last hundred of something, as the app counts its rates.
class LastHundred {
public:
    void add(int value) {
        values_.push_back(value);
        if (values_.size() > 100) values_.erase(values_.begin());
    }
    int count() const { return static_cast<int>(values_.size()); }
    double average(double whenEmpty) const {
        if (values_.empty()) return whenEmpty;
        double sum = 0;
        for (int v : values_) sum += v;
        return sum / static_cast<double>(values_.size());
    }
    int percent() const { return static_cast<int>(average(1) * 100 + 0.5); }
    const std::vector<int>& values() const { return values_; }

private:
    std::vector<int> values_;
};

enum class Tier { Plain, Warm, Hot, RedHot };

// New York's published levels, in percent.
struct Level {
    Tier tier;
    const char* name;
    int acceptance, completion, onTime;
};
inline constexpr Level kLevels[] = {{Tier::Warm, "Warm", 65, 95, 75}, {Tier::Hot, "Hot", 85, 95, 80}, {Tier::RedHot, "Red Hot", 85, 97, 85}};
inline constexpr int kDeliveriesToALevel = 10;

inline double priorityOf(Tier tier) { return tier == Tier::RedHot ? 0.6 : tier == Tier::Hot ? 0.4 : tier == Tier::Warm ? 0.2 : 0; }

struct Workday {
    int day = -1, weekday = 0;  // 0 is Sunday
    int64_t earned = 0;         // cents
    int deliveries = 0;
    int onlineSeconds = 0, activeSeconds = 0;
};

struct Record {
    LastHundred ratings, accepted, completed, onTime;
    int lifetime = 0;
    int64_t balance = 0, week = 0, earned = 0;  // cents
    int lastFastPayDay = -1, weekNumber = -1;

    bool remindOfRush = false;
    std::vector<Workday> days;  // the last ones with work, the newest at the end
    static constexpr size_t kDaysKept = 7;

    double rating() const { return ratings.average(5.0); }
    bool has(const Level& level) const {
        return accepted.percent() >= level.acceptance && completed.percent() >= level.completion && onTime.percent() >= level.onTime;
    }
    Tier tier() const {
        Tier best = Tier::Plain;
        for (const Level& level : kLevels)
            if (lifetime >= kDeliveriesToALevel && has(level)) best = level.tier;
        return best;
    }
    // Under these the real company closes the account; here it is a warning.
    bool atRisk() const { return (ratings.count() >= 20 && rating() < 4.2) || (completed.count() >= 20 && completed.percent() < 90); }

    void earn(int64_t cents) { balance += cents, week += cents, earned += cents, today().earned += cents; }

    Workday& today() {
        if (days.empty() || days.back().day != day_) days.push_back({day_, weekday_, 0, 0, 0, 0});
        if (days.size() > kDaysKept) days.erase(days.begin());
        return days.back();
    }

    void startOfDay(int day, int weekday = 0) {
        day_ = day, weekday_ = weekday;
        if (day < 0 || day / 7 == weekNumber) return;
        if (weekNumber >= 0) week = 0;
        weekNumber = day / 7;
    }

    // The game's wallet holds whole dollars; the cents stay in the app.
    int64_t payOutDollars(int64_t fee) {
        const int64_t dollars = std::max<int64_t>(0, (balance - fee) / 100);
        if (dollars > 0) balance -= dollars * 100 + fee;
        return dollars;
    }

private:
    int day_ = -1, weekday_ = 0;
};

inline std::string save(const Record& r) {
    std::ostringstream out;
    out << "version 1\nlifetime " << r.lifetime << "\nbalance " << r.balance << "\nweek " << r.week << "\nearned " << r.earned
        << "\nfastpay " << r.lastFastPayDay << "\nweeknumber " << r.weekNumber;
    const auto list = [&](const char* name, const LastHundred& values) {
        out << "\n" << name;
        for (int v : values.values()) out << ' ' << v;
    };
    list("ratings", r.ratings), list("accepted", r.accepted), list("completed", r.completed), list("ontime", r.onTime);
    if (r.remindOfRush) out << "\nremind 1";
    for (const Workday& d : r.days)
        out << "\nday " << d.day << ' ' << d.weekday << ' ' << d.earned << ' ' << d.deliveries << ' ' << d.onlineSeconds << ' ' << d.activeSeconds;
    out << "\nend\n";
    return out.str();
}

// FALSE, and OUT as it was, for a file that is cut short or not ours.
inline bool load(const std::string& text, Record& out) {
    Record r;
    std::istringstream lines(text);
    std::string line;
    bool known = false, whole = false;
    while (std::getline(lines, line)) {
        std::istringstream words(line);
        std::string name;
        words >> name;
        const auto list = [&](LastHundred& values, int low, int high) {
            for (int v; words >> v;) values.add(std::clamp(v, low, high));
        };
        if (name == "version") { int v = 0; words >> v; known = v == 1; }
        else if (name == "lifetime") words >> r.lifetime;
        else if (name == "balance") words >> r.balance;
        else if (name == "week") words >> r.week;
        else if (name == "earned") words >> r.earned;
        else if (name == "fastpay") words >> r.lastFastPayDay;
        else if (name == "weeknumber") words >> r.weekNumber;
        else if (name == "ratings") list(r.ratings, 1, 5);
        else if (name == "accepted") list(r.accepted, 0, 1);
        else if (name == "completed") list(r.completed, 0, 1);
        else if (name == "ontime") list(r.onTime, 0, 1);
        else if (name == "remind") words >> r.remindOfRush;
        else if (name == "day") {
            Workday d;
            if (words >> d.day >> d.weekday >> d.earned >> d.deliveries >> d.onlineSeconds >> d.activeSeconds && r.days.size() < Record::kDaysKept) r.days.push_back(d);
        }
        else if (name == "end") whole = true;
    }
    if (!known || !whole || r.balance < 0 || r.lifetime < 0) return false;
    out = r;
    return true;
}

}  // namespace hotbox
