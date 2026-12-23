#include "agenda.hpp"

namespace ajanda {

std::optional<Agenda> Agenda::create(const Config& config) {
    const auto timer = Pomodoro::create(config);
    if (!timer) return std::nullopt;
    return Agenda(*timer);
}

bool Agenda::set_done(int id, bool done) {
    if (!tasks_.set_done(id, done)) return false;
    if (done && selected_ == id) clear_selection();
    return true;
}

bool Agenda::remove_task(int id) {
    if (!tasks_.remove(id)) return false;
    if (selected_ == id) clear_selection();
    return true;
}

bool Agenda::select(int id) {
    const auto task = tasks_.find(id);
    if (!task || task->done) return false;
    selected_ = id;
    return true;
}

}  // namespace ajanda
