#pragma once

namespace ajanda {

// Pomodoro sırasında içinde bulunulan dilim.
enum class Phase { Work, ShortBreak, LongBreak };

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

}  // namespace ajanda
