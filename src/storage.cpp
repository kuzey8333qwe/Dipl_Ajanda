// Agenda::save ve Agenda::load. Kayıt biçimi (sürüm 1):
//
//   AJANDA 1
//   <tamamlanan> <çalışılan id, yoksa 0> <sıradaki id> <görev sayısı>
//   <id> <bitti 0/1> <pomodoro> <başlık bayt> <not bayt>      her görev için,
//   <başlık><not>                                             liste sırasıyla
//
// Metinlerin önünde uzunluğu yazdığı için kaçış karakteri gerekmez: not her şeyi içerebilir.
#include <charconv>
#include <system_error>
#include <utility>
#include <vector>

#include "agenda.hpp"

namespace ajanda {

namespace {

constexpr std::string_view kHeader = "AJANDA 1\n";  // biçim değişirse sayı artar

// Aşağıdakiler `in`in başından okur ve okunanı düşer; uymuyorsa false döner.
bool read_number(std::string_view& in, int& out, char end) {
    const char* const last = in.data() + in.size();
    const auto result = std::from_chars(in.data(), last, out);
    if (result.ec != std::errc{} || result.ptr == last || *result.ptr != end) return false;
    in.remove_prefix(static_cast<std::size_t>(result.ptr - in.data()) + 1);
    return true;
}

bool read_text(std::string_view& in, int length, std::string& out) {
    if (length < 0 || static_cast<std::size_t>(length) > in.size()) return false;
    out = in.substr(0, static_cast<std::size_t>(length));
    in.remove_prefix(out.size());
    return true;
}

bool read_task(std::string_view& in, Task& task) {
    int done = 0;
    int title_size = 0;
    int note_size = 0;
    if (!read_number(in, task.id, ' ') || !read_number(in, done, ' ') ||
        !read_number(in, task.pomodoros, ' ') || !read_number(in, title_size, ' ') ||
        !read_number(in, note_size, '\n')) {
        return false;
    }
    if (done != 0 && done != 1) return false;
    task.done = done == 1;

    std::string line_end;
    return read_text(in, title_size, task.title) && read_text(in, note_size, task.note) &&
           read_text(in, 1, line_end) && line_end == "\n";
}

}  // namespace

std::string Agenda::save() const {
    std::string out(kHeader);
    out += std::to_string(timer_.completed_pomodoros()) + ' ' +
           std::to_string(selected_.value_or(0)) + ' ' + std::to_string(tasks_.next_id()) + ' ' +
           std::to_string(tasks_.tasks().size()) + '\n';
    for (const Task& task : tasks_.tasks()) {
        out += std::to_string(task.id) + ' ' + (task.done ? '1' : '0') + ' ' +
               std::to_string(task.pomodoros) + ' ' + std::to_string(task.title.size()) + ' ' +
               std::to_string(task.note.size()) + '\n';
        out += task.title;
        out += task.note;
        out += '\n';
    }
    return out;
}

bool Agenda::load(std::string_view data) {
    if (data.substr(0, kHeader.size()) != kHeader) return false;
    data.remove_prefix(kHeader.size());

    int completed = 0;
    int selected = 0;
    int next_id = 0;
    int count = 0;
    if (!read_number(data, completed, ' ') || !read_number(data, selected, ' ') ||
        !read_number(data, next_id, ' ') || !read_number(data, count, '\n') || count < 0) {
        return false;
    }

    std::vector<Task> tasks;
    for (int i = 0; i < count; ++i) {  // uydurma büyük bir sayı ilk eksik görevde durur
        Task task;
        if (!read_task(data, task)) return false;
        tasks.push_back(std::move(task));
        if (tasks.size() > TaskList::kMaxTasks) return false;
    }
    if (!data.empty()) return false;  // fazlalık da bozukluktur

    // Önce kopyaya yüklenir; her şey geçerliyse tek atamayla devreye girer.
    Agenda loaded = *this;
    loaded.selected_.reset();
    if (!loaded.timer_.restore(completed) || !loaded.tasks_.restore(std::move(tasks), next_id)) {
        return false;
    }
    if (selected != 0 && !loaded.select(selected)) return false;

    *this = std::move(loaded);
    return true;
}

}  // namespace ajanda
