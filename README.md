# Научный калькулятор

Консольный научный калькулятор на C++20. Математические функции вынесены в отдельную библиотеку `lib_calculator`, история вычислений обрабатывается модулем `History`, а пользовательский интерфейс находится в `science_calculator`.

## Возможности

- Арифметические операции: сложение, вычитание, умножение, деление и возведение в степень.
- Инженерные функции: корень n-й степени, `sin`, `cos`, `tg` и `ctg`.
- Выбор единиц угла: радианы или градусы.
- Просмотр, сохранение и загрузка истории вычислений.
- Модульные тесты на GoogleTest.
- Логирование с помощью spdlog.

## Требования

- CMake 3.20 или новее.
- Компилятор с поддержкой C++20 (например, GCC 10+, Clang 10+ или Visual Studio 2019 16.11+).
- Доступ к GitHub при первой конфигурации CMake, поскольку GoogleTest и spdlog загружаются через FetchContent.

## Сборка

Из корневого каталога проекта выполните:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

CMake загрузит GoogleTest и spdlog автоматически. Исполняемый файл будет создан в `build/bin/`.

## Запуск

Linux / macOS:

```bash
./build/bin/science_calculator
./build/bin/science_calculator --help
./build/bin/science_calculator --mode=scientific
```

Windows (из каталога проекта, для одноконфигурационного генератора):

```powershell
.\build\bin\science_calculator.exe --help
.\build\bin\science_calculator.exe --mode=scientific
```

Поддерживаемые параметры командной строки:

| Параметр | Назначение |
|---|---|
| `--help` | Показать справку. |
| `--mode=scientific` | Сразу открыть инженерный режим. Также принимается `--mode=engineering`. |
| `--load-history ФАЙЛ` | Загрузить историю из указанного файла при запуске. |
| `--log-level=УРОВЕНЬ` | Установить уровень логирования: `trace`, `debug`, `info`, `warn`, `error`, `critical` или `off`. |

## Запуск тестов

После сборки выполните:

```bash
ctest --test-dir build --output-on-failure
```

Либо запустите тестовый исполняемый файл напрямую:

```bash
./build/bin/tests_calculator
```

## Структура проекта

```text
.
├── CMakeLists.txt
├── cmake/
│   └── Dependencies.cmake
├── include/
│   └── Scientific.hpp
├── src/
│   ├── CMakeLists.txt
│   ├── History.cpp
│   ├── History.hpp
│   ├── ScienceCalculator.cpp
│   ├── ScienceCalculator.hpp
│   ├── Scientific.cpp
│   └── main.cpp
└── tests/
    ├── CMakeLists.txt
    ├── tests_History.cpp
    └── tests_Scientific.cpp
```

## Версии зависимостей

По умолчанию используются GoogleTest `v1.15.0` и spdlog `v1.14.1`. Версии можно переопределить при конфигурации:

```bash
cmake -S . -B build -DDEPS_GTEST_TAG=v1.15.0 -DDEPS_SPDLOG_TAG=v1.14.1
```
