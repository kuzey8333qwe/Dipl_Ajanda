#include <string>

#include "agenda.hpp"
#include "bridge.hpp"
#include "mini_test.hpp"

using ajanda::Agenda;

namespace {
Agenda empty_agenda() { return *Agenda::create(); }

Agenda sample() {
    Agenda agenda = empty_agenda();
    const int first = *agenda.add_task("Ödev \"bir\"");
    const int second = *agenda.add_task("iki");
    const int removed = *agenda.add_task("silinecek");
    agenda.remove_task(removed);
    agenda.set_note(first, "satır 1\n\n3 4 5\r\n\t ğüş ");
    agenda.set_done(second, true);
    agenda.move_task(second, 0);
    agenda.select(first);
    agenda.start();
    agenda.tick(1500);  // göreve 1 pomodoro
    return agenda;
}

// Kayıt reddedilmeli ve var olan veri olduğu gibi kalmalı.
bool rejected(const std::string& data) {
    Agenda agenda = sample();
    const std::string before = agenda.save();
    return !agenda.load(data) && agenda.save() == before;
}

// Sürüm 1 biçiminde kayıt: başlık satırı + verilen gövde.
std::string v1(const std::string& body) { return "AJANDA 1\n" + body; }
}  // namespace

TEST(save_format_is_stable) {
    Agenda agenda = empty_agenda();
    agenda.add_task("ab");
    agenda.set_note(1, "x\ny");
    agenda.select(1);
    CHECK(agenda.save() == v1("0 1 2 1\n1 0 0 2 3\nabx\ny\n"));
}

TEST(load_restores_tasks_selection_and_count) {
    const Agenda original = sample();
    Agenda copy = empty_agenda();
    CHECK(copy.load(original.save()));
    CHECK(copy.save() == original.save());
    CHECK_EQ(1, copy.timer().completed_pomodoros());
    CHECK(copy.selected() == std::optional<int>(1));
    CHECK(copy.tasks().tasks()[0].done);
    CHECK_EQ(1, copy.tasks().find(1)->pomodoros);
    CHECK(copy.tasks().find(1)->note == original.tasks().find(1)->note);
    CHECK_EQ(4, *copy.add_task("yeni"));  // silinen 3 numara geri gelmez
}

TEST(loaded_timer_is_stopped_at_the_start_of_work) {
    Agenda running = sample();  // kısa moladayız
    running.start();
    running.tick(7);
    CHECK(running.load(running.save()));
    CHECK_EQ(ajanda::State::Idle, running.timer().state());
    CHECK_EQ(ajanda::Phase::Work, running.timer().phase());
    CHECK_EQ(1500, running.timer().remaining_sec());
}

TEST(load_rejects_other_versions_and_garbage) {
    CHECK(rejected(""));
    CHECK(rejected("merhaba"));
    CHECK(rejected("{\"tasks\":[]}"));
    CHECK(rejected("AJANDA 0\n0 0 1 0\n"));
    CHECK(rejected("AJANDA 2\n0 0 1 0\n"));
    CHECK(rejected("AJANDA 10\n0 0 1 0\n"));
}

TEST(load_rejects_every_truncation_and_trailing_data) {
    const std::string data = sample().save();
    for (std::size_t size = 0; size < data.size(); ++size) CHECK(rejected(data.substr(0, size)));
    CHECK(rejected(data + "x"));
}

TEST(load_rejects_invalid_values) {
    CHECK(rejected(v1("-1 0 1 0\n")));             // eksi sayaç
    CHECK(rejected(v1("99999999999 0 1 0\n")));    // int'e sığmaz
    CHECK(rejected(v1("0 0 0 0\n")));              // sıradaki id 0
    CHECK(rejected(v1("0 0 1 -1\n")));             // eksi görev sayısı
    CHECK(rejected(v1("0 0 1 2000000000\n")));     // uydurma görev sayısı
    CHECK(rejected(v1("0 7 2 1\n1 0 0 1 0\na\n")));  // olmayan görev çalışılıyor
    CHECK(rejected(v1("0 1 2 1\n1 1 0 1 0\na\n")));  // tamamlanmış görev çalışılıyor
    CHECK(rejected(v1("0 0 1 1\n1 0 0 1 0\na\n")));  // id sıradaki id'den küçük değil
    CHECK(rejected(v1("0 0 2 1\n1 2 0 1 0\na\n")));  // bitti 0/1 değil
    CHECK(rejected(v1("0 0 2 1\n1 0 -1 1 0\na\n")));  // eksi pomodoro
    CHECK(rejected(v1("0 0 2 1\n1 0 0 0 0\n\n")));    // boş başlık
    CHECK(rejected(v1("0 0 2 1\n1 0 0 3 0\na\nb\n")));  // başlıkta satır sonu
    CHECK(rejected(v1("0 0 2 1\n1 0 0 -1 0\na\n")));    // eksi uzunluk
    CHECK(rejected(v1("0 0 3 2\n1 0 0 1 0\na\n1 0 0 1 0\nb\n")));  // aynı id iki kez
    CHECK(rejected(v1("0 0 2 1\n1 0 0 1 5001\na" + std::string(5001, 'x') + "\n")));  // uzun not
}

TEST(bridge_save_and_load) {
    aj_init();
    aj_add_task("a");
    aj_set_note(1, "n");
    const std::string data = aj_save();
    aj_init();
    CHECK_EQ(0, aj_load(nullptr));
    CHECK_EQ(0, aj_load("bozuk"));
    CHECK(data != aj_save());
    CHECK_EQ(1, aj_load(data.c_str()));
    CHECK(data == aj_save());
}
