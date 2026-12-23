#!/usr/bin/env bash
# Çekirdeği WebAssembly'ye derler: web/wasm/ajanda_core.js + .wasm (Linux/macOS; Windows için build_wasm.ps1).
# em++ PATH'te olmalı (emsdk_env.sh) ya da EMXX ile verilir: EMXX=/yol/em++ ./build_wasm.sh
# Kaynak listesi CMakeLists.txt ve build_wasm.ps1 ile aynı olmalı (yeni .cpp eklenince üçünde de ekle).
set -euo pipefail
cd "$(dirname "$0")"

EMXX="${EMXX:-em++}"
mkdir -p web/wasm
rm -f web/wasm/ajanda_core.*

"$EMXX" -std=c++17 -O2 -Wall -Wextra -Wpedantic \
    src/pomodoro.cpp src/task_list.cpp src/agenda.cpp src/storage.cpp src/bridge.cpp \
    -sMODULARIZE -sEXPORT_NAME=createAjanda '-sENVIRONMENT=web,node' \
    -sALLOW_MEMORY_GROWTH '-sEXPORTED_RUNTIME_METHODS=ccall,stringToNewUTF8' '-sEXPORTED_FUNCTIONS=_free' \
    -o web/wasm/ajanda_core.js

test -f web/wasm/ajanda_core.wasm || { echo "emcc başarısız: .wasm üretilmedi" >&2; exit 1; }
echo "Tamam: web/wasm/ajanda_core.js"
