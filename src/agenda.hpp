#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "pomodoro.hpp"
#include "task_list.hpp"

namespace ajanda {

// Sayaç ile görev listesini birleştirir; Pomodoro ve TaskList birbirini tanımaz.
// İkisine de yalnız salt okunur erişim verilir: her değişiklik buradaki işlevlerden geçer,
// böylece seçim kuralları dışarıdan atlatılamaz.
class Agenda {
public:
    // Geçersiz ayarda std::nullopt (Pomodoro::create ile aynı kural).
    static std::optional<Agenda> create(const Config& config = Config{});

    const Pomodoro& timer() const { return timer_; }
    const TaskList& tasks() const { return tasks_; }

    // --- Sayaç: Pomodoro'daki karşılıklarıyla aynı davranır ---
    void start() { timer_.start(); }
    void pause() { timer_.pause(); }
    void reset() { timer_.reset(); }  // görevlere ve seçime dokunmaz
    // Çalışma dilimi bu çağrıda biterse o an seçili göreve 1 pomodoro yazılır.
    bool tick(int seconds);
    bool skip_break() { return timer_.skip_break(); }

    // --- Görevler: TaskList'teki karşılıklarıyla aynı davranır ---
    std::optional<int> add_task(std::string_view title) { return tasks_.add(title); }
    bool rename_task(int id, std::string_view title) { return tasks_.rename(id, title); }
    bool move_task(int id, std::size_t index) { return tasks_.move(id, index); }
    // Not seçimden bağımsızdır (tamamlanmış göreve de yazılır); okumak için tasks().find(id)->note.
    bool set_note(int id, std::string_view note) { return tasks_.set_note(id, note); }
    bool set_done(int id, bool done);  // seçili görev tamamlanırsa seçim kalkar
    bool remove_task(int id);          // seçili görev silinirse seçim kalkar
    std::size_t clear_done() { return tasks_.clear_done(); }  // tamamlanan zaten seçili olamaz

    // --- Seçili görev (isteğe bağlı) ---
    // Yalnız var olan ve tamamlanmamış görev seçilir; aksi halde false ve eski seçim kalır.
    bool select(int id);
    void clear_selection() { selected_.reset(); }
    std::optional<int> selected() const { return selected_; }

    // --- Kalıcılık (storage.cpp) ---
    // Görevler, çalışılan görev ve tamamlanan pomodoro sayısı, sürüm numaralı düz metin olarak.
    // Sayacın o anki dilimi ve kalan süresi kaydedilmez.
    std::string save() const;
    // Ya hep ya hiç: kayıt bozuk, eksik ya da başka sürümdense false döner ve nesne değişmez.
    // Başarılıysa sayaç ilk çalışma diliminde, durmuş halde kurulur.
    bool load(std::string_view data);

private:
    explicit Agenda(const Pomodoro& timer) : timer_(timer) {}

    Pomodoro timer_;
    TaskList tasks_;
    std::optional<int> selected_;
};

}  // namespace ajanda
