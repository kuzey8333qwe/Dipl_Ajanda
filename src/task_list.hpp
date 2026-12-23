#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ajanda {

struct Task {
    int id = 0;  // 1'den başlar, silinse de bir daha kullanılmaz
    std::string title;
    bool done = false;
    int pomodoros = 0;  // bu görev seçiliyken biten çalışma dilimi sayısı
    std::string note;   // çok satırlı düz metin; boşsa not yok
};

// Ajandadaki görev listesi. Sıra ekleme sırasıdır; move ile değiştirilebilir.
class TaskList {
public:
    static constexpr std::size_t kMaxTasks = 1000;
    static constexpr std::size_t kMaxTitleChars = 200;  // bayt değil karakter (UTF-8)
    static constexpr std::size_t kMaxNoteChars = 5000;  // başlıktaki gibi karakter sayılır

    // Başlığın baş ve sonundaki boşluklar atılır. Boş, çok uzun ya da kontrol karakteri
    // (satır sonu, sekme...) içeren başlık ve dolu liste reddedilir (std::nullopt).
    // Başarılıysa yeni görevin id'si döner.
    std::optional<int> add(std::string_view title);

    // Aşağıdakiler, o id'de görev yoksa false döner ve liste değişmez.
    bool rename(int id, std::string_view title);  // başlık kuralları add ile aynı
    bool set_done(int id, bool done);
    bool remove(int id);
    bool add_pomodoro(int id);                    // görevin sayacını bir artırır
    // Notu olduğu gibi saklar (kırpmaz, satır sonlarına dokunmaz); boş metin notu siler.
    // kMaxNoteChars'tan uzun not reddedilir (false) ve eski not kalır.
    bool set_note(int id, std::string_view note);

    std::size_t pending_count() const;  // tamamlanmamış görev sayısı

    // Görevi `index` sırasına (0 = en üst) taşır; aradakiler bir kayar.
    // Bilinmeyen id ya da liste dışı index'te false döner.
    bool move(int id, std::size_t index);

    std::size_t clear_done();  // tamamlananları siler, kaç tane sildiğini döner

    // Kayıttan yükleme: listeyi verilenle değiştirir. Bir görev bile kurallara uymuyorsa
    // (tekrar eden id, geçersiz başlık, uzun not...) false döner ve liste değişmez.
    bool restore(std::vector<Task> tasks, int next_id);
    int next_id() const { return next_id_; }  // silinen id'ler yeniden verilmesin diye kaydedilir

    // Görevin kopyasını döner: liste değişince geçersiz kalacak bir işaretçi vermiyoruz.
    std::optional<Task> find(int id) const;

    const std::vector<Task>& tasks() const { return tasks_; }

private:
    std::vector<Task>::iterator position_of(int id);  // yoksa tasks_.end()

    std::vector<Task> tasks_;
    int next_id_ = 1;
};

}  // namespace ajanda
