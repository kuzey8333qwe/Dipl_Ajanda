# Cekirdegi WebAssembly'ye derler: web\wasm\ajanda_core.js + .wasm
# emsdk yolu farkliysa: $env:EMSDK = 'D:\yol\emsdk'
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

$emsdk = if ($env:EMSDK) { $env:EMSDK } else { 'C:\Projeler\emsdk' }
# em++ tam yoluyla cagriliyor: emsdk_env betigi her kabukta PATH'i ayarlamiyor
$emcc = "$emsdk\upstream\emscripten\em++.exe"
if (-not (Test-Path $emcc)) { throw "emcc bulunamadi: $emcc" }
$env:EM_CONFIG = "$emsdk\.emscripten"

New-Item -ItemType Directory -Force web\wasm | Out-Null
Remove-Item web\wasm\ajanda_core.* -ErrorAction SilentlyContinue
# Kaynak listesi CMakeLists.txt ve build_wasm.sh ile ayni olmali
$sources = 'src\pomodoro.cpp', 'src\task_list.cpp', 'src\agenda.cpp', 'src\storage.cpp', 'src\bridge.cpp'

# emcc uyarilari stderr'e yazar; basariyi cikis koduna bakarak anliyoruz
$ErrorActionPreference = 'Continue'
& $emcc -std=c++17 -O2 -Wall -Wextra -Wpedantic @sources `
    -sMODULARIZE -sEXPORT_NAME=createAjanda '-sENVIRONMENT=web,node' `
    -sALLOW_MEMORY_GROWTH '-sEXPORTED_RUNTIME_METHODS=ccall,stringToNewUTF8' '-sEXPORTED_FUNCTIONS=_free' `
    -o web\wasm\ajanda_core.js
if ($LASTEXITCODE -ne 0 -or -not (Test-Path web\wasm\ajanda_core.wasm)) { throw "emcc basarisiz ($LASTEXITCODE)" }
Write-Host 'Tamam: web\wasm\ajanda_core.js'
