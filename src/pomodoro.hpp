#pragma once

#include <optional>

namespace ajanda {

// Pomodoro sırasında içinde bulunulan dilim.
enum class Phase { Work, ShortBreak, LongBreak };

// Kayıttan okunan sayaçların üst sınırı: sonraki ++ işlemleri int'i taşırmasın.
constexpr int kMaxCount = 1'000'000'000;

// Sayacın çalışma durumu.
enum class State { Idle, Running, Paused };

// Süreler saniye cinsindendir. Varsayılanlar klasik Pomodoro tekniğidir.
struct Config {
    int work_sec = 25 * 60;
    int short_break_sec = 5 * 60;
    int long_break_sec = 15 * 60;
    int rounds_before_long = 4;  // kaç pomodoro sonra uzun mola gelsin

    // Süreler 1 saniye ile 24 saat arasında, tur sayısı 1 ile 100 arasında olmalı.
    bool is_valid() const;
};

// Pomodoro durum makinesi. Gerçek saati okumaz: zamanı dışarıdan alır (tick),
// bu yüzden ekrana ve tarayıcıya bağlı olmadan test edilebilir.
class Pomodoro {
public:
    // Geçersiz ayarda nesne üretmez (std::nullopt döner). Hata fırlatmıyoruz:
    // WebAssembly'ye derlerken istisna (exception) kullanmak istemiyoruz.
    static std::optional<Pomodoro> create(const Config& config = Config{});

    void start();  // Idle veya Paused iken Running yapar; zaten çalışıyorsa bir şey yapmaz
    void pause();  // Running iken Paused yapar; diğer durumlarda bir şey yapmaz
    void reset();  // Her şeyi başa alır: Idle, ilk çalışma dilimi, 0 tamamlanan pomodoro
    // Kayıttan yükleme: reset gibi, ama tamamlanan sayısı `completed` olur. Negatifse false.
    bool restore(int completed);

    // Zamanı `seconds` saniye ilerletir. Yalnız Running iken işler; 0 ve negatif değerler yok sayılır.
    // Dilim biterse true döner: sıradaki dilim yüklenir ve durum Idle olur (kullanıcı start() deyince başlar).
    // Dilimin kalan süresini aşan saniyeler atılır (tek tick'te iki dilim geçilmez).
    bool tick(int seconds);

    // Molayı (kısa ya da uzun) erken bitirir: çalışma dilimine döner, durum Idle olur, true döner.
    // Çalışma diliminde false döner ve bir şey değişmez: yarım çalışma "atlanıp" sayılmasın diye.
    bool skip_break();

    Phase phase() const { return phase_; }
    State state() const { return state_; }
    int remaining_sec() const { return remaining_sec_; }
    int phase_total_sec() const;
    int completed_pomodoros() const { return completed_; }
    const Config& config() const { return config_; }

private:
    explicit Pomodoro(const Config& config);

    int duration_of(Phase phase) const;
    void finish_phase();

    Config config_;
    Phase phase_ = Phase::Work;
    State state_ = State::Idle;
    int remaining_sec_ = 0;
    int completed_ = 0;
};

}  // namespace ajanda
