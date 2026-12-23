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

std::optional<Pomodoro> Pomodoro::create(const Config& config) {
    if (!config.is_valid()) return std::nullopt;
    return Pomodoro(config);
}

Pomodoro::Pomodoro(const Config& config) : config_(config) {
    remaining_sec_ = duration_of(phase_);
}

int Pomodoro::duration_of(Phase phase) const {
    switch (phase) {
        case Phase::Work: return config_.work_sec;
        case Phase::ShortBreak: return config_.short_break_sec;
        case Phase::LongBreak: return config_.long_break_sec;
    }
    return config_.work_sec;  // enum'un tüm değerleri yukarıda; derleyici uyarısı için
}

int Pomodoro::phase_total_sec() const { return duration_of(phase_); }

void Pomodoro::start() {
    if (state_ == State::Idle || state_ == State::Paused) state_ = State::Running;
}

void Pomodoro::pause() {
    if (state_ == State::Running) state_ = State::Paused;
}

bool Pomodoro::tick(int seconds) {
    if (state_ != State::Running || seconds <= 0) return false;

    if (seconds < remaining_sec_) {
        remaining_sec_ -= seconds;
        return false;
    }
    finish_phase();
    return true;
}

bool Pomodoro::skip_break() {
    if (phase_ == Phase::Work) return false;
    phase_ = Phase::Work;
    remaining_sec_ = duration_of(phase_);
    state_ = State::Idle;
    return true;
}

// Biten dilimden sonraki dilimi yükler. Çalışma biterse pomodoro sayılır;
// her `rounds_before_long` pomodoroda uzun mola, diğerlerinde kısa mola gelir.
void Pomodoro::finish_phase() {
    if (phase_ == Phase::Work) {
        ++completed_;
        phase_ = (completed_ % config_.rounds_before_long == 0) ? Phase::LongBreak
                                                                : Phase::ShortBreak;
    } else {
        phase_ = Phase::Work;
    }
    remaining_sec_ = duration_of(phase_);
    state_ = State::Idle;
}

bool Pomodoro::restore(int completed) {
    if (completed < 0 || completed > kMaxCount) return false;
    reset();
    completed_ = completed;
    return true;
}

void Pomodoro::reset() {
    phase_ = Phase::Work;
    state_ = State::Idle;
    completed_ = 0;
    remaining_sec_ = duration_of(phase_);
}

}  // namespace ajanda
