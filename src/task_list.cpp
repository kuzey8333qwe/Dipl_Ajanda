#include "task_list.hpp"

#include <algorithm>
#include <iterator>
#include <set>
#include <utility>

#include "pomodoro.hpp"  // kMaxCount

namespace ajanda {

namespace {

// std::isspace kullanmıyoruz: Türkçe harflerin baytları `char` içinde negatif olabilir
// ve std::isspace'e negatif değer vermek tanımsız davranıştır.
bool is_blank(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

std::string_view trim(std::string_view text) {
    while (!text.empty() && is_blank(text.front())) text.remove_prefix(1);
    while (!text.empty() && is_blank(text.back())) text.remove_suffix(1);
    return text;
}

// Başlıkta görünen bir şey var mı? Web'den ya da Word'den yapıştırılan metin yalnız görünmeyen
// boşluklardan oluşabilir. clean_title'a konmadı: restore onu kullanır, böyle bir başlığı olan
// eski kayıt "bozuk" sayılıp hiç açılmazdı.
bool has_visible_char(std::string_view text) {
    constexpr std::string_view kInvisible[] = {
        " ",
        "\xC2\xA0",      // U+00A0 bölünemez boşluk
        "\xE2\x80\x8B",  // U+200B sıfır genişlikli boşluk
        "\xE2\x80\x8C",  // U+200C
        "\xE2\x80\x8D",  // U+200D
        "\xE2\x80\xAF",  // U+202F dar bölünemez boşluk
        "\xE2\x81\xA0",  // U+2060
        "\xEF\xBB\xBF",  // U+FEFF
    };
    while (!text.empty()) {
        const auto hit = std::find_if(std::begin(kInvisible), std::end(kInvisible), [text](std::string_view blank) {
            return text.substr(0, blank.size()) == blank;
        });
        if (hit == std::end(kInvisible)) return true;
        text.remove_prefix(hit->size());
    }
    return false;
}

// UTF-8'de devam baytları 10xxxxxx biçimindedir; onları saymazsak karakter sayısı çıkar.
std::size_t char_count(std::string_view text) {
    std::size_t count = 0;
    for (char c : text) {
        if ((static_cast<unsigned char>(c) & 0xC0) != 0x80) ++count;
    }
    return count;
}

bool has_control_char(std::string_view text) {
    for (char c : text) {
        const auto byte = static_cast<unsigned char>(c);
        if (byte < 0x20 || byte == 0x7F) return true;
    }
    return false;
}

std::optional<std::string> clean_title(std::string_view raw) {
    const std::string_view title = trim(raw);
    if (title.empty() || has_control_char(title) || char_count(title) > TaskList::kMaxTitleChars) {
        return std::nullopt;
    }
    return std::string(title);
}

}  // namespace

std::optional<int> TaskList::add(std::string_view title) {
    auto cleaned = clean_title(title);
    if (!cleaned || !has_visible_char(*cleaned) || tasks_.size() >= kMaxTasks) return std::nullopt;

    const int id = next_id_++;
    tasks_.push_back(Task{id, std::move(*cleaned), false, 0, {}});
    return id;
}

std::vector<Task>::iterator TaskList::position_of(int id) {
    return std::find_if(tasks_.begin(), tasks_.end(),
                        [id](const Task& task) { return task.id == id; });
}

bool TaskList::rename(int id, std::string_view title) {
    const auto it = position_of(id);
    auto cleaned = clean_title(title);
    if (it == tasks_.end() || !cleaned || !has_visible_char(*cleaned)) return false;

    it->title = std::move(*cleaned);
    return true;
}

bool TaskList::set_done(int id, bool done) {
    const auto it = position_of(id);
    if (it == tasks_.end()) return false;

    it->done = done;
    return true;
}

bool TaskList::add_pomodoro(int id) {
    const auto it = position_of(id);
    if (it == tasks_.end()) return false;

    ++it->pomodoros;
    return true;
}

bool TaskList::set_note(int id, std::string_view note) {
    const auto it = position_of(id);
    if (it == tasks_.end() || char_count(note) > kMaxNoteChars) return false;

    it->note = note;
    return true;
}

bool TaskList::remove(int id) {
    const auto it = position_of(id);
    if (it == tasks_.end()) return false;

    tasks_.erase(it);
    return true;
}

bool TaskList::move(int id, std::size_t index) {
    const auto from = position_of(id);
    if (from == tasks_.end() || index >= tasks_.size()) return false;

    // std::rotate aradaki parçayı tek adım döndürür; silip yeniden eklemeye gerek kalmaz.
    const auto to = tasks_.begin() + static_cast<std::ptrdiff_t>(index);
    if (to < from) {
        std::rotate(to, from, from + 1);
    } else {
        std::rotate(from, from + 1, to + 1);
    }
    return true;
}

std::size_t TaskList::clear_done() {
    // remove_if silmez, yalnız kalacakları öne toplar; asıl silmeyi erase yapar.
    const auto first_removed =
        std::remove_if(tasks_.begin(), tasks_.end(), [](const Task& task) { return task.done; });
    const auto removed = static_cast<std::size_t>(tasks_.end() - first_removed);
    tasks_.erase(first_removed, tasks_.end());
    return removed;
}

bool TaskList::restore(std::vector<Task> tasks, int next_id) {
    if (tasks.size() > kMaxTasks || next_id < 1 || next_id > kMaxCount) return false;

    std::set<int> ids;
    for (const Task& task : tasks) {
        const bool valid = task.id >= 1 && task.id < next_id && ids.insert(task.id).second &&
                           clean_title(task.title) == task.title &&
                           char_count(task.note) <= kMaxNoteChars &&
                           task.pomodoros >= 0 && task.pomodoros <= kMaxCount;
        if (!valid) return false;
    }
    tasks_ = std::move(tasks);
    next_id_ = next_id;
    return true;
}

std::size_t TaskList::pending_count() const {
    return static_cast<std::size_t>(
        std::count_if(tasks_.begin(), tasks_.end(), [](const Task& task) { return !task.done; }));
}

std::optional<Task> TaskList::find(int id) const {
    for (const Task& task : tasks_) {
        if (task.id == id) return task;
    }
    return std::nullopt;
}

}  // namespace ajanda
