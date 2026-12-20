#include "pomodoro.hpp"

namespace ajanda {

namespace {
constexpr int kMaxPhaseSec = 24 * 60 * 60;
constexpr int kMaxRounds = 100;

bool in_range(int value, int low, int high) { return value >= low && value <= high; }
}  // namespace

bool Config::is_valid() const {
    return in_range(work_sec, 1, kMaxPhaseSec) &&
           in_range(short_break_sec, 1, kMaxPhaseSec) &&
           in_range(long_break_sec, 1, kMaxPhaseSec) &&
           in_range(rounds_before_long, 1, kMaxRounds);
}

}  // namespace ajanda
