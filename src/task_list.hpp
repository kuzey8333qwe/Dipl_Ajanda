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
};

// Ajandadaki görev listesi. Sıra, ekleme sırasıdır.
class TaskList {
public:
    static constexpr std::size_t kMaxTasks = 1000;
    static constexpr std::size_t kMaxTitleChars = 200;  // bayt değil karakter (UTF-8)

    // Başlığın baş ve sonundaki boşluklar atılır. Boş, çok uzun ya da kontrol karakteri
    // (satır sonu, sekme...) içeren başlık ve dolu liste reddedilir (std::nullopt).
    // Başarılıysa yeni görevin id'si döner.
    std::optional<int> add(std::string_view title);

    // Görevin kopyasını döner: liste değişince geçersiz kalacak bir işaretçi vermiyoruz.
    std::optional<Task> find(int id) const;

    const std::vector<Task>& tasks() const { return tasks_; }

private:
    std::vector<Task> tasks_;
    int next_id_ = 1;
};

}  // namespace ajanda
