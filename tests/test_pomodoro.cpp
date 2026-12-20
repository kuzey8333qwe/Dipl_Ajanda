#include "mini_test.hpp"
#include "pomodoro.hpp"

using ajanda::Config;
using ajanda::Phase;
using ajanda::Pomodoro;
using ajanda::State;

TEST(create_rejects_invalid_config) {
    Config cfg;
    cfg.work_sec = 0;
    CHECK(!Pomodoro::create(cfg).has_value());
}

TEST(new_pomodoro_starts_idle_in_work_phase) {
    auto p = Pomodoro::create();
    CHECK(p.has_value());
    CHECK_EQ(State::Idle, p->state());
    CHECK_EQ(Phase::Work, p->phase());
    CHECK_EQ(25 * 60, p->remaining_sec());
    CHECK_EQ(25 * 60, p->phase_total_sec());
    CHECK_EQ(0, p->completed_pomodoros());
}

TEST(start_moves_idle_to_running) {
    auto p = Pomodoro::create();
    p->start();
    CHECK_EQ(State::Running, p->state());
}

TEST(pause_moves_running_to_paused_and_start_resumes) {
    auto p = Pomodoro::create();
    p->start();
    p->pause();
    CHECK_EQ(State::Paused, p->state());
    p->start();
    CHECK_EQ(State::Running, p->state());
}

TEST(pause_does_nothing_when_idle) {
    auto p = Pomodoro::create();
    p->pause();
    CHECK_EQ(State::Idle, p->state());
}

TEST(start_twice_stays_running) {
    auto p = Pomodoro::create();
    p->start();
    p->start();
    CHECK_EQ(State::Running, p->state());
}

TEST(reset_returns_to_initial_state) {
    auto p = Pomodoro::create();
    p->start();
    p->reset();
    CHECK_EQ(State::Idle, p->state());
    CHECK_EQ(Phase::Work, p->phase());
    CHECK_EQ(25 * 60, p->remaining_sec());
    CHECK_EQ(0, p->completed_pomodoros());
}

TEST(custom_config_is_used) {
    Config cfg;
    cfg.work_sec = 90;
    auto p = Pomodoro::create(cfg);
    CHECK(p.has_value());
    CHECK_EQ(90, p->remaining_sec());
    CHECK_EQ(90, p->config().work_sec);
}
