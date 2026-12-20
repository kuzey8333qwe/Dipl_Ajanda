#include "mini_test.hpp"
#include "pomodoro.hpp"

using ajanda::Config;

TEST(config_defaults_are_classic_pomodoro) {
    Config cfg;
    CHECK_EQ(25 * 60, cfg.work_sec);
    CHECK_EQ(5 * 60, cfg.short_break_sec);
    CHECK_EQ(15 * 60, cfg.long_break_sec);
    CHECK_EQ(4, cfg.rounds_before_long);
}

TEST(config_defaults_are_valid) {
    CHECK(Config{}.is_valid());
}

TEST(config_rejects_zero_and_negative_durations) {
    Config cfg;
    cfg.work_sec = 0;
    CHECK(!cfg.is_valid());

    cfg = Config{};
    cfg.short_break_sec = -1;
    CHECK(!cfg.is_valid());

    cfg = Config{};
    cfg.long_break_sec = 0;
    CHECK(!cfg.is_valid());
}

TEST(config_rejects_bad_round_count) {
    Config cfg;
    cfg.rounds_before_long = 0;
    CHECK(!cfg.is_valid());

    cfg.rounds_before_long = 101;
    CHECK(!cfg.is_valid());
}

TEST(config_rejects_durations_longer_than_a_day) {
    Config cfg;
    cfg.work_sec = 24 * 60 * 60 + 1;
    CHECK(!cfg.is_valid());
}

TEST(config_accepts_boundary_values) {
    Config cfg;
    cfg.work_sec = 1;
    cfg.short_break_sec = 24 * 60 * 60;
    cfg.rounds_before_long = 100;
    CHECK(cfg.is_valid());
}
