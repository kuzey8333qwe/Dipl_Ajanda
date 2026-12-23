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
