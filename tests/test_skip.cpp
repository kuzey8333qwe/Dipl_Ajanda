#include "mini_test.hpp"
#include "pomodoro.hpp"

using ajanda::Config;
using ajanda::Phase;
using ajanda::Pomodoro;
using ajanda::State;

namespace {
Pomodoro make_short() {
    Config cfg;
    cfg.work_sec = 10;
    cfg.short_break_sec = 3;
    cfg.long_break_sec = 6;
    return *Pomodoro::create(cfg);
}

void finish_phase(Pomodoro& p) {
    p.start();
    p.tick(p.remaining_sec());
}
}  // namespace

TEST(skip_break_returns_to_work_from_short_break) {
    auto p = make_short();
    finish_phase(p);  // 1 pomodoro bitti, kısa mola yüklendi
    p.start();
    p.tick(1);
    CHECK(p.skip_break());
    CHECK_EQ(Phase::Work, p.phase());
    CHECK_EQ(10, p.remaining_sec());
    CHECK_EQ(State::Idle, p.state());
    CHECK_EQ(1, p.completed_pomodoros());  // mola atlamak sayıyı değiştirmez
}

TEST(skip_break_works_for_long_break_too) {
    auto p = make_short();
    for (int i = 1; i <= 3; ++i) {
        finish_phase(p);  // çalışma
        finish_phase(p);  // kısa mola
    }
    finish_phase(p);  // 4. çalışma, ardından uzun mola
    CHECK_EQ(Phase::LongBreak, p.phase());
    CHECK(p.skip_break());
    CHECK_EQ(Phase::Work, p.phase());
    CHECK_EQ(4, p.completed_pomodoros());
}

TEST(skip_break_does_nothing_during_work) {
    auto p = make_short();
    p.start();
    p.tick(4);
    CHECK(!p.skip_break());
    CHECK_EQ(Phase::Work, p.phase());
    CHECK_EQ(6, p.remaining_sec());
    CHECK_EQ(State::Running, p.state());
}

TEST(skip_break_works_while_break_is_paused) {
    auto p = make_short();
    finish_phase(p);
    p.start();
    p.pause();
    CHECK(p.skip_break());
    CHECK_EQ(Phase::Work, p.phase());
    CHECK_EQ(State::Idle, p.state());
}

TEST(skipped_break_does_not_change_next_long_break_timing) {
    auto p = make_short();
    for (int i = 1; i <= 3; ++i) {
        finish_phase(p);
        p.skip_break();  // her molayı atla
    }
    finish_phase(p);  // 4. pomodoro
    CHECK_EQ(Phase::LongBreak, p.phase());
}

TEST(long_session_keeps_counts_consistent) {
    // 12 pomodoro: her 4. ardından uzun mola; sayaç ve dilimler tutarlı kalmalı
    auto p = make_short();
    int long_breaks = 0;
    for (int i = 1; i <= 12; ++i) {
        finish_phase(p);
        if (p.phase() == Phase::LongBreak) ++long_breaks;
        finish_phase(p);  // mola (kısa ya da uzun)
        CHECK_EQ(Phase::Work, p.phase());
    }
    CHECK_EQ(12, p.completed_pomodoros());
    CHECK_EQ(3, long_breaks);
}
