# Dipl_Ajanda

Pomodoro sayacı entegre, basit bir ajanda. Mantık **C++** ile yazılır, arayüz HTML/CSS ile, ikisi WebAssembly ile bağlanır.

**Durum:** adım 4/6 tamam (çekirdekler, WebAssembly arayüzü, görev-pomodoro birleştirmesi). Sırada: kalıcılık.

**Veri saklanmıyor:** sayfayı yenileyince ya da kapatınca görevler ve sayaç silinir (kalıcılık adım 5'te).

## Görev ve pomodoro birlikte

`Agenda`, `Pomodoro` ile `TaskList`'i birleştirir; arayüz yalnız bunu kullanır.

```cpp
auto agenda = ajanda::Agenda::create();
auto id = agenda->add_task("Rapor yaz");
agenda->select(*id);                 // yalnız tamamlanmamış görev seçilir
agenda->start();
agenda->tick(25 * 60);               // çalışma dilimi biter, göreve 1 pomodoro yazılır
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
```

Sayfa dosyadan (`file://`) açılırsa WebAssembly yüklenmez; bir web sunucusu gerekir.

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

Diğer işlemler: `rename`, `remove`, `move` (sırayı değiştirir), `find`, `pending_count`.

## Derleme ve test (Windows, Visual Studio 2026)

```
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```
