# minikvdb

[English version](README.md)

> **Примечание:** Код написан вручную. ИИ использовался для ревью и как современный инструмент для поиска информации.

Учебная in-memory база данных key-value на C++ с Boost.

## Возможности

- Хранение пар ключ-значение в памяти
- TTL (Time To Live) для каждой записи
- LRU-вытеснение при превышении максимального размера кэша
- Снапшоты на диск (восстановление при запуске)
- Интерактивная REPL-консоль
- TCP-сервер для удалённого доступа
- Потокобезопасный API хранилища

## Компоненты

| Модуль | Заголовок | Описание |
|--------|-----------|----------|
| **value** | `value.hpp` | Тип значения: `int`, `double` или `string` через `boost::variant` |
| **storage** | `storage.hpp` | In-memory кэш с LRU-эвикцией и TTL через `boost::multi_index_container` |
| **serializer** | `serializer.hpp` | Сериализация/десериализация хранилища через Boost.Serialization |
| **repository** | `repository.hpp` | Управление каталогом БД и атомарной записью снапшотов |
| **repl** | `repl.hpp` | Парсер команд, общий для REPL и TCP-сервера |
| **server** | `server.hpp` | Асинхронный TCP-сервер на Boost.Asio |

## Технологии

- C++20, GCC/Clang
- CMake 3.20+ с пресетами
- vcpkg-менеджер пакетов
- Библиотеки Boost: Asio, MultiIndex, Serialization, Filesystem, System, Tokenizer, Algorithm, Chrono, Program_options, Thread

## Сборка

```bash
# Конфигурация (использует CMakePresets.json)
cmake --preset linux-default

# Сборка
cmake --build build

# Бинарник: build/minikvdb
```

Требуется vcpkg, установленный в `$HOME/vcpkg`. Путь можно изменить в `CMakePresets.json`.

## Запуск тестов

```bash
cmake --preset linux-default
cmake --build build
ctest --test-dir build
```

## Использование

### REPL-режим (по умолчанию)

```bash
./build/minikvdb
./build/minikvdb --db-dir ./mydb --max-size 500
```

### Режим TCP-сервера

```bash
./build/minikvdb --serve --port 12345
```

### Подключение через nc

```bash
nc localhost 12345
```

Далее можно вводить команды:

```
SET mykey "hello"
GET mykey
SET counter 42 60
DEL mykey
EXPIRE counter 120
SIZE
DUMP
QUIT
```

### Команды

| Команда | Синтаксис | Описание |
|---------|-----------|----------|
| `SET` | `SET key value [TTL]` | Установить значение по ключу. Необязательный TTL в секундах. |
| `GET` | `GET key` | Получить значение по ключу. |
| `DEL` | `DEL key` | Удалить ключ. |
| `EXPIRE` | `EXPIRE key TTL` | Установить TTL (секунды) на существующий ключ. |
| `SIZE` | `SIZE` | Количество записей. |
| `DUMP` | `DUMP` | Сохранить состояние в файл снапшота. |
| `QUIT` | `QUIT` | Выход. |

Значения автоматически определяют тип: целые, дробные или строки.

## Лицензия

Это учебный проект. Используйте по своему усмотрению.
