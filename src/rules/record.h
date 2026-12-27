#pragma once
#include <algorithm>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace dasher {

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

enum class Tier { Dasher, Silver, Gold, Platinum };

struct Record {
    LastHundred ratings, accepted, completed, onTime;
    int lifetime = 0;
    int64_t balance = 0, week = 0, earned = 0;  // cents
    int lastFastPayDay = -1, weekNumber = -1;

    double rating() const { return ratings.average(5.0); }
    // New York's published levels: acceptance / completion / on time.
    Tier tier() const {
        const int a = accepted.percent(), c = completed.percent(), t = onTime.percent();
        if (lifetime < 10) return Tier::Dasher;
        if (a >= 85 && c >= 97 && t >= 85) return Tier::Platinum;
        if (a >= 85 && c >= 95 && t >= 80) return Tier::Gold;
        if (a >= 65 && c >= 95 && t >= 75) return Tier::Silver;
        return Tier::Dasher;
    }
    // Under these the real company closes the account; here it is a warning.
    bool atRisk() const { return (ratings.count() >= 20 && rating() < 4.2) || (completed.count() >= 20 && completed.percent() < 90); }

    void earn(int64_t cents) { balance += cents, week += cents, earned += cents; }

    void startOfDay(int day) {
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
        else if (name == "end") whole = true;
    }
    if (!known || !whole || r.balance < 0 || r.lifetime < 0) return false;
    out = r;
    return true;
}

}  // namespace dasher
