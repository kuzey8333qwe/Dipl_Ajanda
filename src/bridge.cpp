#include "bridge.hpp"

#include <cstddef>
#include <cstdio>

#include "agenda.hpp"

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

ajanda::Agenda& agenda() {
    static ajanda::Agenda instance = *ajanda::Agenda::create();  // varsayılan ayar her zaman geçerli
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

AJ_EXPORT void aj_init() { agenda() = *ajanda::Agenda::create(); }

AJ_EXPORT void aj_start() { agenda().start(); }
AJ_EXPORT void aj_pause() { agenda().pause(); }
AJ_EXPORT void aj_reset() { agenda().reset(); }
AJ_EXPORT int aj_tick(int seconds) { return agenda().tick(seconds); }
AJ_EXPORT int aj_skip_break() { return agenda().skip_break(); }

// Metin alan işlevlerde nullptr reddedilir: std::string_view'e nullptr vermek tanımsız davranıştır.
AJ_EXPORT int aj_add_task(const char* title) {
    if (title == nullptr) return 0;
    return agenda().add_task(title).value_or(0);
}

AJ_EXPORT int aj_rename_task(int id, const char* title) {
    return title != nullptr && agenda().rename_task(id, title);
}

AJ_EXPORT int aj_set_note(int id, const char* note) {
    return note != nullptr && agenda().set_note(id, note);
}

AJ_EXPORT int aj_set_done(int id, int done) { return agenda().set_done(id, done != 0); }
AJ_EXPORT int aj_remove_task(int id) { return agenda().remove_task(id); }

AJ_EXPORT int aj_move_task(int id, int index) {
    // Negatif sayı size_t'ye çevrilince dev bir sayı olur; anlamı belli olsun diye burada ret.
    return index >= 0 && agenda().move_task(id, static_cast<std::size_t>(index));
}

AJ_EXPORT int aj_clear_done() { return static_cast<int>(agenda().clear_done()); }

AJ_EXPORT int aj_select_task(int id) {
    if (id == 0) {  // görev id'leri 1'den başlar
        agenda().clear_selection();
        return 1;
    }
    return agenda().select(id);
}

AJ_EXPORT const char* aj_save() {
    static std::string data;
    data = agenda().save();
    return data.c_str();
}

AJ_EXPORT int aj_load(const char* data) { return data != nullptr && agenda().load(data); }

AJ_EXPORT const char* aj_state_json() {
    static std::string json;  // dönen işaretçi yaşasın diye işlevin dışında da kalıcı
    const ajanda::Pomodoro& timer = agenda().timer();

    json = "{\"phase\":\"";
    json += phase_name(timer.phase());
    json += "\",\"state\":\"";
    json += state_name(timer.state());
    json += "\",\"remaining\":" + std::to_string(timer.remaining_sec());
    json += ",\"total\":" + std::to_string(timer.phase_total_sec());
    json += ",\"completed\":" + std::to_string(timer.completed_pomodoros());
    json += ",\"rounds\":" + std::to_string(timer.config().rounds_before_long);
    json += ",\"pending\":" + std::to_string(agenda().tasks().pending_count());
    json += ",\"selected\":" + std::to_string(agenda().selected().value_or(0));  // 0: seçim yok
    json += ",\"tasks\":[";
    const char* separator = "";
    for (const ajanda::Task& task : agenda().tasks().tasks()) {
        json += separator;
        json += "{\"id\":" + std::to_string(task.id) + ",\"title\":";
        ajanda::append_json_string(json, task.title);
        json += ",\"note\":";
        ajanda::append_json_string(json, task.note);
        json += ",\"done\":";
        json += task.done ? "true" : "false";
        json += ",\"pomodoros\":" + std::to_string(task.pomodoros);
        json += '}';
        separator = ",";
    }
    json += "]}";
    return json.c_str();
}
}
