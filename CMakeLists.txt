cmake_minimum_required(VERSION 3.20)
project(dipl_ajanda LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /permissive- /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Çekirdek: ekrandan ve tarayıcıdan bağımsız mantık.
# Aynı kaynaklar build_wasm.ps1 / build_wasm.sh ile WebAssembly'ye de derlenir.
add_library(ajanda_core STATIC
  src/pomodoro.cpp
  src/task_list.cpp
  src/agenda.cpp
  src/storage.cpp
  src/bridge.cpp
)
target_include_directories(ajanda_core PUBLIC src)

# Testler: dış kütüphane kullanmayan küçük bir test düzeni (tests/mini_test.hpp)
enable_testing()
add_executable(ajanda_tests
  tests/test_main.cpp
  tests/test_config.cpp
  tests/test_pomodoro.cpp
  tests/test_tick.cpp
  tests/test_skip.cpp
  tests/test_task_add.cpp
  tests/test_task_edit.cpp
  tests/test_task_order.cpp
  tests/test_task_note.cpp
  tests/test_bridge.cpp
  tests/test_agenda.cpp
  tests/test_storage.cpp
)
target_link_libraries(ajanda_tests PRIVATE ajanda_core)
add_test(NAME ajanda_tests COMMAND ajanda_tests)
