#include "mini_test.hpp"
#include "pomodoro.hpp"

using ajanda::Config;
using ajanda::Phase;
using ajanda::Pomodoro;
using ajanda::State;

namespace {
// Testleri kısa tutmak için küçük süreli bir ayar: 10 sn çalışma, 3 sn kısa mola, 6 sn uzun mola.
Pomodoro make_short() {
    Config cfg;
    cfg.work_sec = 10;
    cfg.short_break_sec = 3;
    cfg.long_break_sec = 6;
    cfg.rounds_before_long = 4;
    return *Pomodoro::create(cfg);
}

// Bir çalışma dilimini baştan sona çalıştırır (start + tüm süre).
void finish_work(Pomodoro& p) {
    p.start();
    p.tick(p.remaining_sec());
}

// Bir molayı baştan sona çalıştırır.
void finish_break(Pomodoro& p) {
    p.start();
    p.tick(p.remaining_sec());
}
}  // namespace

TEST(tick_counts_down_while_running) {
    auto p = make_short();
    p.start();
    CHECK(!p.tick(4));
    CHECK_EQ(6, p.remaining_sec());
    CHECK_EQ(State::Running, p.state());
}

TEST(tick_is_ignored_when_idle) {
    auto p = make_short();
    CHECK(!p.tick(5));
    CHECK_EQ(10, p.remaining_sec());
}

TEST(tick_is_ignored_when_paused) {
    auto p = make_short();
    p.start();
    p.tick(3);
    p.pause();
    CHECK(!p.tick(5));
    CHECK_EQ(7, p.remaining_sec());
}

TEST(tick_ignores_zero_and_negative) {
    auto p = make_short();
    p.start();
    CHECK(!p.tick(0));
    CHECK(!p.tick(-5));
    CHECK_EQ(10, p.remaining_sec());
}

TEST(finishing_work_counts_a_pomodoro_and_starts_short_break) {
    auto p = make_short();
    p.start();
    CHECK(p.tick(10));
    CHECK_EQ(1, p.completed_pomodoros());
    CHECK_EQ(Phase::ShortBreak, p.phase());
    CHECK_EQ(3, p.remaining_sec());
    CHECK_EQ(State::Idle, p.state());
}

TEST(exact_end_and_overshoot_both_finish_the_phase) {
    auto a = make_short();
    a.start();
    CHECK(a.tick(10));

    auto b = make_short();
    b.start();
    CHECK(b.tick(500));
    CHECK_EQ(1, b.completed_pomodoros());
    CHECK_EQ(Phase::ShortBreak, b.phase());
    CHECK_EQ(3, b.remaining_sec());  // fazla saniyeler sonraki dilime taşmaz
}

TEST(break_ends_back_to_work_without_counting) {
    auto p = make_short();
    finish_work(p);
    finish_break(p);
    CHECK_EQ(Phase::Work, p.phase());
    CHECK_EQ(1, p.completed_pomodoros());
    CHECK_EQ(10, p.remaining_sec());
    CHECK_EQ(State::Idle, p.state());
}

TEST(fourth_pomodoro_is_followed_by_long_break) {
    auto p = make_short();
    for (int i = 1; i <= 3; ++i) {
        finish_work(p);
        CHECK_EQ(Phase::ShortBreak, p.phase());
        finish_break(p);
    }
    finish_work(p);
    CHECK_EQ(4, p.completed_pomodoros());
    CHECK_EQ(Phase::LongBreak, p.phase());
    CHECK_EQ(6, p.remaining_sec());
}

TEST(cycle_restarts_after_long_break) {
    auto p = make_short();
    for (int i = 1; i <= 4; ++i) {
        finish_work(p);
        finish_break(p);
    }
    // 5. pomodoro: 5 % 4 != 0 olduğu için kısa mola gelir
    finish_work(p);
    CHECK_EQ(5, p.completed_pomodoros());
    CHECK_EQ(Phase::ShortBreak, p.phase());
}

TEST(rounds_before_long_is_configurable) {
    Config cfg;
    cfg.work_sec = 5;
    cfg.rounds_before_long = 2;
    auto p = *Pomodoro::create(cfg);
    finish_work(p);
    CHECK_EQ(Phase::ShortBreak, p.phase());
    finish_break(p);
    finish_work(p);
    CHECK_EQ(Phase::LongBreak, p.phase());
}

TEST(reset_after_progress_clears_everything) {
    auto p = make_short();
    finish_work(p);
    finish_break(p);
    p.start();
    p.tick(4);
    p.reset();
    CHECK_EQ(State::Idle, p.state());
    CHECK_EQ(Phase::Work, p.phase());
    CHECK_EQ(10, p.remaining_sec());
    CHECK_EQ(0, p.completed_pomodoros());
}
