#include "bridge.hpp"

#include <cstddef>
#include <cstdio>

#include "pomodoro.hpp"
#include "task_list.hpp"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define AJ_EXPORT EMSCRIPTEN_KEEPALIVE  // derleyici bu işlevi silmesin, JS görebilsin
#else
#define AJ_EXPORT
#endif

namespace ajanda {

void append_json_string(std::string& out, std::string_view text) {
    out += '"';
    for (const char c : text) {
        // char işaretli olabilir: Türkçe harflerin baytları kontrol karakteri sanılmasın.
        const auto byte = static_cast<unsigned char>(c);
        if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if (byte < 0x20) {
            char code[7];
            std::snprintf(code, sizeof code, "\\u%04x", static_cast<unsigned>(byte));
            out += code;
        } else {
            out += c;
        }
    }
    out += '"';
}

}  // namespace ajanda

namespace {

struct App {
    ajanda::Pomodoro timer = *ajanda::Pomodoro::create();  // varsayılan ayar her zaman geçerli
    ajanda::TaskList tasks;
};

App& app() {
    static App instance;
    return instance;
}

const char* phase_name(ajanda::Phase phase) {
    switch (phase) {
        case ajanda::Phase::Work: return "work";
        case ajanda::Phase::ShortBreak: return "short";
        case ajanda::Phase::LongBreak: return "long";
    }
    return "work";
}

const char* state_name(ajanda::State state) {
    switch (state) {
        case ajanda::State::Idle: return "idle";
        case ajanda::State::Running: return "running";
        case ajanda::State::Paused: return "paused";
    }
    return "idle";
}

}  // namespace

extern "C" {

AJ_EXPORT void aj_init() { app() = App{}; }

AJ_EXPORT void aj_start() { app().timer.start(); }
AJ_EXPORT void aj_pause() { app().timer.pause(); }
AJ_EXPORT void aj_reset() { app().timer.reset(); }
AJ_EXPORT int aj_tick(int seconds) { return app().timer.tick(seconds); }
AJ_EXPORT int aj_skip_break() { return app().timer.skip_break(); }

// Metin alan işlevlerde nullptr reddedilir: std::string_view'e nullptr vermek tanımsız davranıştır.
AJ_EXPORT int aj_add_task(const char* title) {
    if (title == nullptr) return 0;
    return app().tasks.add(title).value_or(0);
}

AJ_EXPORT int aj_rename_task(int id, const char* title) {
    return title != nullptr && app().tasks.rename(id, title);
}

AJ_EXPORT int aj_set_done(int id, int done) { return app().tasks.set_done(id, done != 0); }
AJ_EXPORT int aj_remove_task(int id) { return app().tasks.remove(id); }

AJ_EXPORT int aj_move_task(int id, int index) {
    // Negatif sayı size_t'ye çevrilince dev bir sayı olur; anlamı belli olsun diye burada ret.
    return index >= 0 && app().tasks.move(id, static_cast<std::size_t>(index));
}

AJ_EXPORT int aj_clear_done() { return static_cast<int>(app().tasks.clear_done()); }

AJ_EXPORT const char* aj_state_json() {
    static std::string json;  // dönen işaretçi yaşasın diye işlevin dışında da kalıcı
    const ajanda::Pomodoro& timer = app().timer;

    json = "{\"phase\":\"";
    json += phase_name(timer.phase());
    json += "\",\"state\":\"";
    json += state_name(timer.state());
    json += "\",\"remaining\":" + std::to_string(timer.remaining_sec());
    json += ",\"total\":" + std::to_string(timer.phase_total_sec());
    json += ",\"completed\":" + std::to_string(timer.completed_pomodoros());
    json += ",\"pending\":" + std::to_string(app().tasks.pending_count());
    json += ",\"tasks\":[";
    const char* separator = "";
    for (const ajanda::Task& task : app().tasks.tasks()) {
        json += separator;
        json += "{\"id\":" + std::to_string(task.id) + ",\"title\":";
        ajanda::append_json_string(json, task.title);
        json += ",\"done\":";
        json += task.done ? "true" : "false";
        json += '}';
        separator = ",";
    }
    json += "]}";
    return json.c_str();
}
}
