# Dipl_Ajanda

Pomodoro sayacı entegre, basit bir ajanda. Mantık **C++** ile yazılır, arayüz HTML/CSS ile, ikisi WebAssembly ile bağlanır.

**Durum:** adım 1/6 sürüyor (Pomodoro çekirdeği).

## Derleme ve test (Windows, Visual Studio 2026)

```
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```
