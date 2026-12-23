#include <string>

#include "bridge.hpp"
#include "mini_test.hpp"

namespace {
const char* const kEmpty =
    "{\"phase\":\"work\",\"state\":\"idle\",\"remaining\":1500,\"total\":1500,"
    "\"completed\":0,\"rounds\":4,\"pending\":0,\"selected\":0,\"tasks\":[]}";

std::string state() { return aj_state_json(); }
bool contains(const std::string& part) { return state().find(part) != std::string::npos; }
std::string escaped(std::string_view text) {
    std::string out;
    ajanda::append_json_string(out, text);
    return out;
}
}  // namespace

TEST(bridge_empty_state) {
    aj_init();
    CHECK(state() == kEmpty);
}

TEST(bridge_timer_start_tick_pause_reset) {
    aj_init();
    aj_start();
    CHECK_EQ(0, aj_tick(5));
    CHECK(contains("\"state\":\"running\",\"remaining\":1495"));
    aj_pause();
    CHECK_EQ(0, aj_tick(5));
    CHECK(contains("\"state\":\"paused\",\"remaining\":1495"));
    aj_reset();
    CHECK(state() == kEmpty);
}

TEST(bridge_finished_phase_and_skip_break) {
    aj_init();
    CHECK_EQ(0, aj_skip_break());  // çalışma diliminde atlanacak mola yok
    aj_start();
    CHECK_EQ(1, aj_tick(1500));
    CHECK(contains("\"phase\":\"short\",\"state\":\"idle\",\"remaining\":300,\"total\":300,\"completed\":1"));
    CHECK_EQ(1, aj_skip_break());
    CHECK(contains("\"phase\":\"work\""));
}

TEST(bridge_task_operations) {
    aj_init();
    CHECK_EQ(1, aj_add_task("  Rapor yaz  "));
    CHECK_EQ(2, aj_add_task("b"));
    CHECK(contains("\"pending\":2,\"selected\":0,\"tasks\":["
                   "{\"id\":1,\"title\":\"Rapor yaz\",\"note\":\"\",\"done\":false,\"pomodoros\":0},"
                   "{\"id\":2,\"title\":\"b\",\"note\":\"\",\"done\":false,\"pomodoros\":0}]"));
    CHECK_EQ(1, aj_rename_task(2, "c"));
    CHECK_EQ(1, aj_move_task(2, 0));
    CHECK_EQ(1, aj_set_done(1, 1));
    CHECK(contains("\"pending\":1,\"selected\":0,\"tasks\":["
                   "{\"id\":2,\"title\":\"c\",\"note\":\"\",\"done\":false,\"pomodoros\":0},"
                   "{\"id\":1,\"title\":\"Rapor yaz\",\"note\":\"\",\"done\":true,\"pomodoros\":0}]"));
    CHECK_EQ(1, aj_clear_done());
    CHECK_EQ(1, aj_remove_task(2));
    CHECK(contains("\"tasks\":[]"));
}

TEST(bridge_rejects_null_bad_id_and_bad_index) {
    aj_init();
    CHECK_EQ(0, aj_add_task(nullptr));
    CHECK_EQ(0, aj_add_task("   "));
    CHECK(state() == kEmpty);
    CHECK_EQ(1, aj_add_task("a"));
    const std::string before = state();
    CHECK_EQ(0, aj_rename_task(1, nullptr));
    CHECK_EQ(0, aj_rename_task(9, "x"));
    CHECK_EQ(0, aj_set_done(9, 1));
    CHECK_EQ(0, aj_remove_task(9));
    CHECK_EQ(0, aj_move_task(1, -1));
    CHECK_EQ(0, aj_move_task(1, 1));
    CHECK(state() == before);
}

TEST(json_string_escapes_quotes_backslash_and_control_chars) {
    CHECK(escaped("a\"b\\c") == "\"a\\\"b\\\\c\"");
    CHECK(escaped("\n\t\x01\x1f") == "\"\\u000a\\u0009\\u0001\\u001f\"");
    CHECK(escaped(std::string_view("\0", 1)) == "\"\\u0000\"");
    CHECK(escaped("ğüş") == "\"ğüş\"");  // UTF-8 baytları olduğu gibi kalır
}

TEST(bridge_title_with_quotes_is_escaped_in_state) {
    aj_init();
    aj_add_task("\"x\" \\ y");
    CHECK(contains("\"title\":\"\\\"x\\\" \\\\ y\""));
}

TEST(bridge_select_task_and_earn_pomodoro) {
    aj_init();
    aj_add_task("a");
    CHECK_EQ(0, aj_select_task(9));
    CHECK_EQ(0, aj_select_task(-1));
    CHECK_EQ(1, aj_select_task(1));
    CHECK(contains("\"selected\":1,"));
    aj_start();
    CHECK_EQ(1, aj_tick(1500));
    CHECK(contains("\"done\":false,\"pomodoros\":1}"));
    CHECK_EQ(1, aj_select_task(0));
    CHECK(contains("\"selected\":0,"));
    aj_select_task(1);
    aj_set_done(1, 1);
    CHECK(contains("\"selected\":0,"));
}

TEST(bridge_note_is_set_escaped_and_cleared) {
    aj_init();
    aj_add_task("a");
    CHECK_EQ(1, aj_set_note(1, "\"x\" \\ y\nz\r\t\x01"));
    CHECK(contains("\"note\":\"\\\"x\\\" \\\\ y\\u000az\\u000d\\u0009\\u0001\""));
    CHECK_EQ(1, aj_set_note(1, ""));
    CHECK(contains("\"note\":\"\","));
}

TEST(bridge_rejects_bad_note_and_keeps_old_one) {
    aj_init();
    aj_add_task("a");
    aj_set_note(1, "eski");
    const std::string before = state();
    CHECK_EQ(0, aj_set_note(1, nullptr));
    CHECK_EQ(0, aj_set_note(9, "x"));
    CHECK_EQ(0, aj_set_note(1, std::string(5001, 'x').c_str()));
    CHECK(state() == before);
}
