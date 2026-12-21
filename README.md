# Dipl_Ajanda

Pomodoro sayacı entegre, basit bir ajanda. Mantık **C++** ile yazılır, arayüz HTML/CSS ile, ikisi WebAssembly ile bağlanır.

**Durum:** adım 2/6 tamam (Pomodoro ve görev listesi çekirdekleri). Sırada: WebAssembly ve ilk arayüz.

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
