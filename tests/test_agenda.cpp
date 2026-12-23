#include <optional>

#include "agenda.hpp"
#include "mini_test.hpp"

using ajanda::Agenda;
using ajanda::Config;

namespace {
// 10 sn çalışma, 3 sn kısa mola, 6 sn uzun mola; id'leri 1 ve 2 olan iki görev.
Agenda make_agenda() {
    Config cfg;
    cfg.work_sec = 10;
    cfg.short_break_sec = 3;
    cfg.long_break_sec = 6;
    Agenda agenda = *Agenda::create(cfg);
    agenda.add_task("a");
    agenda.add_task("b");
    return agenda;
}

bool selected_is(const Agenda& agenda, int id) { return agenda.selected() == std::optional<int>(id); }

int pomodoros_of(const Agenda& agenda, int id) { return agenda.tasks().find(id)->pomodoros; }

// Sıradaki dilimi (çalışma ya da mola) baştan sona çalıştırır.
void finish_phase(Agenda& agenda) {
    agenda.start();
    agenda.tick(agenda.timer().remaining_sec());
}
}  // namespace

TEST(agenda_rejects_invalid_config) {
    Config cfg;
    cfg.work_sec = 0;
    CHECK(!Agenda::create(cfg));
}

TEST(agenda_starts_without_selection_and_timer_works) {
    auto agenda = make_agenda();
    CHECK(!agenda.selected());
    agenda.start();
    CHECK(agenda.tick(10));
    CHECK_EQ(1, agenda.timer().completed_pomodoros());
}

TEST(select_accepts_only_existing_pending_tasks) {
    auto agenda = make_agenda();
    CHECK(agenda.select(1));
    CHECK(!agenda.select(99));
    CHECK(selected_is(agenda, 1));  // reddedilen seçim eskisini bozmaz
    agenda.set_done(2, true);
    CHECK(!agenda.select(2));
    CHECK(selected_is(agenda, 1));
    agenda.clear_selection();
    CHECK(!agenda.selected());
}

TEST(completing_the_selected_task_clears_selection) {
    auto agenda = make_agenda();
    agenda.select(1);
    CHECK(agenda.set_done(2, true));  // başka görev seçimi etkilemez
    CHECK(selected_is(agenda, 1));
    CHECK(agenda.set_done(1, true));
    CHECK(!agenda.selected());
    CHECK(agenda.set_done(1, false));  // geri açmak seçimi geri getirmez
    CHECK(!agenda.selected());
}

TEST(removing_the_selected_task_clears_selection) {
    auto agenda = make_agenda();
    agenda.select(1);
    CHECK(agenda.remove_task(2));
    CHECK(selected_is(agenda, 1));
    CHECK(agenda.remove_task(1));
    CHECK(!agenda.selected());
}

TEST(clear_done_never_leaves_a_dangling_selection) {
    auto agenda = make_agenda();
    agenda.select(1);
    agenda.set_done(1, true);
    CHECK_EQ(std::size_t{1}, agenda.clear_done());
    CHECK(!agenda.selected());
}

TEST(rename_and_move_keep_the_selection) {
    auto agenda = make_agenda();
    agenda.select(2);
    CHECK(agenda.rename_task(2, "c"));
    CHECK(agenda.move_task(2, 0));
    CHECK(selected_is(agenda, 2));
}

TEST(finished_work_is_written_to_the_selected_task) {
    auto agenda = make_agenda();
    agenda.select(1);
    finish_phase(agenda);
    CHECK_EQ(1, pomodoros_of(agenda, 1));
    CHECK_EQ(0, pomodoros_of(agenda, 2));
}

TEST(unfinished_work_and_ignored_ticks_write_nothing) {
    auto agenda = make_agenda();
    agenda.select(1);
    CHECK(!agenda.tick(100));  // başlatılmadı
    agenda.start();
    CHECK(!agenda.tick(9));
    agenda.pause();
    CHECK(!agenda.tick(100));
    CHECK_EQ(0, pomodoros_of(agenda, 1));
}

TEST(break_end_and_skip_write_nothing) {
    auto agenda = make_agenda();
    agenda.select(1);
    finish_phase(agenda);  // çalışma: 1
    finish_phase(agenda);  // mola sonuna kadar
    CHECK_EQ(1, pomodoros_of(agenda, 1));
    finish_phase(agenda);  // çalışma: 2
    CHECK(agenda.skip_break());
    CHECK_EQ(2, pomodoros_of(agenda, 1));
}

TEST(pomodoro_goes_to_the_task_selected_when_work_ends) {
    auto agenda = make_agenda();
    agenda.select(1);
    agenda.start();
    agenda.tick(9);
    agenda.select(2);
    CHECK(agenda.tick(1));
    CHECK_EQ(0, pomodoros_of(agenda, 1));
    CHECK_EQ(1, pomodoros_of(agenda, 2));
}

TEST(work_without_selection_counts_only_on_the_timer) {
    auto agenda = make_agenda();
    agenda.select(1);
    agenda.set_done(1, true);  // seçim kalktı: tamamlanan göreve yazılmaz
    finish_phase(agenda);
    CHECK_EQ(1, agenda.timer().completed_pomodoros());
    CHECK_EQ(0, pomodoros_of(agenda, 1));
    CHECK_EQ(0, pomodoros_of(agenda, 2));
}

TEST(reset_rename_and_move_keep_task_pomodoros) {
    auto agenda = make_agenda();
    agenda.select(2);
    finish_phase(agenda);
    agenda.reset();
    CHECK_EQ(0, agenda.timer().completed_pomodoros());
    agenda.rename_task(2, "c");
    agenda.move_task(2, 0);
    CHECK_EQ(1, pomodoros_of(agenda, 2));
    CHECK(selected_is(agenda, 2));
}
