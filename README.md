# kdz3-dlog

Header-only библиотека dlog: логгер с отложенной записью (C++17).

## Сборка

    cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug && cmake --build build-debug -j
    cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release && cmake --build build-release -j

## Запуск

    ./build-debug/demo

## Использование

    #include "dlog/logger.hpp"
    dlog::log::info(DLOG_FMT("x = {}"), 42);
    dlog::log::flush();

Число аргументов проверяется на этапе компиляции. Коллекции, пары и вложенные коллекции печатаются автоматически.