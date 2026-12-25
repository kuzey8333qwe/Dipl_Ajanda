# Dipl_Ajanda

Pomodoro sayacı entegre, basit bir ajanda. Mantık **C++** ile yazılır, arayüz HTML/CSS ile, ikisi WebAssembly ile bağlanır.

![Sayaç, görev listesi ve seçili görevin notu](docs/ekran.jpg)

**Durum:** çekirdekler, WebAssembly arayüzü, görev-pomodoro birleştirmesi, kalıcılık ve test/yayın iş akışı hazır. Canlı demo henüz açık değil.

## Ekran

Üstte sayaç kartı, altında solda görevler, sağda seçilen görevin notu (dar ekranda alt alta). Bir göreve tıklayınca görev **açılır**: notu görünür ve görevin düğmeleri çıkar. Pomodoronun yazılacağı **çalışılan görev** ayrıdır, "Bu göreve çalış" ile seçilir; başka görevin notuna bakmak onu değiştirmez.

## Veriler nerede durur

Yalnız bu tarayıcıda (`localStorage`); sunucuya bir şey gönderilmez. Tarayıcı verisini silersen, başka tarayıcıya ya da adrese geçersen görevler gelmez. Yedek ya da eşitleme yoktur.

- Saklanan: görevler (başlık, not, tamamlandı, pomodoro sayısı, sıra), çalışılan görev, tamamlanan pomodoro sayısı.
- Saklanmayan: sayacın o anki dilimi ve kalan süresi. Yenileyince sayaç ilk çalışma diliminde, durmuş bekler.
- Depo kapalı ya da doluysa uygulama çalışır, ekranda "Kaydedilemedi" yazar.
- İki sekmede açıkken ilk yazan kazanır: diğeri kaydetmeyi bırakır ve sayfayı yenilemeni ister.
- Okunamayan kayıt silinmez, `dipl_ajanda.okunamayan.1` (2, 3...) anahtarında kalır.

## Görev ve pomodoro birlikte

`Agenda`, `Pomodoro` ile `TaskList`'i birleştirir; arayüz yalnız bunu kullanır.

```cpp
auto agenda = ajanda::Agenda::create();
auto id = agenda->add_task("Rapor yaz");
agenda->set_note(*id, "giriş\nsonuç");   // en çok 5000 karakter; boş metin siler
agenda->select(*id);                 // yalnız tamamlanmamış görev seçilir
agenda->start();
agenda->tick(25 * 60);               // çalışma dilimi biter, göreve 1 pomodoro yazılır
std::string kayit = agenda->save();  // sürüm numaralı düz metin
bool oldu = agenda->load(kayit);     // bozuk kayıtta false, hiçbir şey değişmez
```

- Seçim isteğe bağlıdır; seçili görev silinir ya da tamamlanırsa seçim kalkar.
- Mola bitişi ve mola atlama pomodoro yazmaz; sayacı sıfırlamak görevlerin sayısını silmez.

## Tarayıcıda çalıştırma

Emscripten (emsdk) gerekir. Varsayılan yol `C:\Projeler\emsdk`; farklıysa `EMSDK` değişkeniyle verilir.

```
powershell -ExecutionPolicy Bypass -File build_wasm.ps1    # Linux/macOS: ./build_wasm.sh
python -m http.server -d web 8000                          # sonra http://localhost:8000
node tests/wasm_test.js                                    # derlenmiş modülün testi
node tests/clock_test.js                                   # süre hesabının testi
node tests/store_test.js                                   # kayıt (localStorage) kurallarının testi
```

Sayfa dosyadan (`file://`) açılırsa WebAssembly yüklenmez; bir web sunucusu gerekir.

## GitHub'da test ve yayın

`.github/workflows/pages.yml` her push'ta C++ testlerini Linux'ta çalıştırır, WebAssembly'yi derler ve Node testlerini koşar. `main` dalında testler geçerse `web/` klasörünü GitHub Pages'e yayınlar; bunun için depo ayarlarında Pages kaynağı "GitHub Actions" seçilmiş olmalı.

## Pomodoro çekirdeği

`Pomodoro`, ekrandan bağımsız bir durum makinesidir.

```cpp
auto p = ajanda::Pomodoro::create();   // 25 dk çalışma, 5 dk mola, 4 turda bir 15 dk uzun mola
p->start();
bool bitti = p->tick(1);               // her saniye çağrılır; dilim bitince true döner
```

- Durumlar: `Idle`, `Running`, `Paused`. Dilimler: `Work`, `ShortBreak`, `LongBreak`.
- Dilim bitince sıradaki dilim yüklenir ve durum `Idle` olur.
- Tasarım kararları ve gerekçeleri: [DECISIONS.md](DECISIONS.md).

## Görev listesi

```cpp
ajanda::TaskList list;
auto id = list.add("Rapor yaz");     // boş ya da 200 karakterden uzun başlıkta std::nullopt
list.set_done(*id, true);
list.clear_done();                   // tamamlananları siler
```

Diğer işlemler: `set_note`, `rename`, `remove`, `move` (sırayı değiştirir), `find`, `pending_count`.

## Derleme ve test (Windows, Visual Studio 2026)

```
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```
