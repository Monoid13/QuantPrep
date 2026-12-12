#pragma once

#include <optional>
#include <string>
#include <vector>

namespace qp {

// Calendar dates as whole day numbers: 0 is 1970-01-01 and every day after adds one. The app turns the
// device's local date into a day number, so "today" follows the user's clock, not UTC.
int dayNumber(int year, int month, int day);
void civilFromDay(int dayNum, int* year, int* month, int* day);
// Strict "YYYY-MM-DD" with a real date (leap years included); nothing for anything else.
std::optional<int> parseIsoDate(const std::string& text);
std::string isoDate(int dayNum);
// 0 = Sunday ... 6 = Saturday.
int weekday(int dayNum);

struct StreakInfo {
    int current = 0;      // consecutive days up to today, or up to yesterday while today is not done yet
    int best = 0;         // the longest run ever
    int days = 0;         // distinct days done
    bool doneToday = false;
};

// Days after `today` are ignored and repeats count once.
StreakInfo computeStreak(std::vector<int> days, int today);

} // namespace qp
