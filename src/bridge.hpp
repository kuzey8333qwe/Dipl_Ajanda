#pragma once

#include <string>
#include <string_view>

// Çekirdek ile arayüz (JavaScript) arasındaki sınır: düz C işlevleri, yalnız sayı ve metin.
// Sayfa başına tek bir Agenda vardır. İşlevler WebAssembly olmadan da
// derlenir ve test edilir. Başarı 1, başarısızlık 0 döner; başarısız işlem durumu değiştirmez.

namespace ajanda {
// Metni JSON dizgisi olarak (tırnaklarıyla) `out` sonuna ekler. Başlıklar kontrol karakteri
// kabul etmez ama notlar eder (satır sonu, sekme...); hepsi kaçışlanır.
void append_json_string(std::string& out, std::string_view text);
}  // namespace ajanda

extern "C" {

void aj_init();  // her şeyi sıfırdan kurar: sayaç ve görevler

void aj_start();
void aj_pause();
void aj_reset();              // yalnız sayacı sıfırlar, görevler kalır
int aj_tick(int seconds);     // dilim bittiyse 1
int aj_skip_break();          // çalışma diliminde 0

int aj_add_task(const char* title);  // yeni görevin id'si; reddedilirse 0
int aj_rename_task(int id, const char* title);
int aj_set_note(int id, const char* note);  // boş metin notu siler
int aj_set_done(int id, int done);
int aj_remove_task(int id);
int aj_move_task(int id, int index);  // index: 0 = en üst
int aj_clear_done();                  // silinen görev sayısı
int aj_select_task(int id);           // tamamlanmamış görevi seçer; id 0 seçimi kaldırır

// Kalıcılık: aj_save'in döndürdüğü metin saklanır, sonra aj_load'a geri verilir.
// aj_load başarısızsa (bozuk ya da başka sürüm) durum değişmez. Dönen metin kuralı aşağıdakiyle aynı.
const char* aj_save();
int aj_load(const char* data);

// Durumun tamamı (JSON). Dönen metin bir sonraki çağrıya kadar geçerlidir.
const char* aj_state_json();
}
