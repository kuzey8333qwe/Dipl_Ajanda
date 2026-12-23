#include <string>

#include "agenda.hpp"
#include "mini_test.hpp"

using ajanda::Agenda;
using ajanda::TaskList;

namespace {
std::string repeat(const std::string& piece, std::size_t times) {
    std::string out;
    for (std::size_t i = 0; i < times; ++i) out += piece;
    return out;
}

std::string note_of(const TaskList& list, int id) { return list.find(id)->note; }
}  // namespace

TEST(new_task_has_empty_note) {
    TaskList list;
    const int id = *list.add("a");
    CHECK(note_of(list, id).empty());
}

TEST(note_is_stored_as_is_with_line_breaks) {
    TaskList list;
    const int id = *list.add("a");
    const std::string note = "  ilk satır\n\n\tikinci\r\n";  // kırpma yok
    CHECK(list.set_note(id, note));
    CHECK(note_of(list, id) == note);
}

TEST(empty_note_deletes_the_note) {
    TaskList list;
    const int id = *list.add("a");
    list.set_note(id, "x");
    CHECK(list.set_note(id, ""));
    CHECK(note_of(list, id).empty());
}

TEST(note_limit_counts_characters_and_keeps_old_note) {
    TaskList list;
    const int id = *list.add("a");
    const std::string full = repeat("ş", TaskList::kMaxNoteChars);  // 5000 karakter, 10000 bayt
    CHECK(list.set_note(id, full));
    CHECK(!list.set_note(id, full + "a"));
    CHECK(note_of(list, id) == full);
}

TEST(set_note_rejects_unknown_id) {
    TaskList list;
    CHECK(!list.set_note(1, "x"));
}

TEST(rename_move_and_done_keep_the_note) {
    Agenda agenda = *Agenda::create();
    const int first = *agenda.add_task("a");
    const int second = *agenda.add_task("b");
    agenda.set_note(second, "not");
    agenda.rename_task(second, "c");
    agenda.move_task(second, 0);
    agenda.set_done(second, true);
    CHECK(note_of(agenda.tasks(), second) == "not");
    CHECK(note_of(agenda.tasks(), first).empty());
    CHECK(agenda.set_note(second, "bitince de yazılır"));
    CHECK(note_of(agenda.tasks(), second) == "bitince de yazılır");
}

TEST(removed_task_takes_its_note_with_it) {
    Agenda agenda = *Agenda::create();
    const int id = *agenda.add_task("a");
    agenda.set_note(id, "gizli");
    agenda.remove_task(id);
    CHECK(!agenda.set_note(id, "x"));
    CHECK(note_of(agenda.tasks(), *agenda.add_task("b")).empty());
}
