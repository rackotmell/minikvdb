# minikvdb

[README на русском](README_RU.md)

> **Note:** The code was written manually. AI was used for code review, and as a modern tool for information retrieval.

An educational in-memory key-value database written in C++ with Boost.

## Features

- In-memory storage with key-value pairs
- Per-record TTL (Time To Live) expiry
- LRU eviction when cache reaches max size
- Snapshot persistence (save/restore on startup)
- Interactive REPL console
- TCP server for remote access
- Thread-safe storage API

## Components

| Module | Header | Description |
|--------|--------|-------------|
| **value** | `value.hpp` | Value type wrapping `int`, `double`, or `string` via `boost::variant` |
| **storage** | `storage.hpp` | In-memory cache with LRU eviction and TTL using `boost::multi_index_container` |
| **serializer** | `serializer.hpp` | Converts store to/from bytes via Boost.Serialization |
| **repository** | `repository.hpp` | Manages DB directory and atomic snapshot writes |
| **repl** | `repl.hpp` | Command parser shared by REPL and TCP server |
| **server** | `server.hpp` | Async TCP server via Boost.Asio |

## Technologies

- C++20, GCC/Clang
- CMake 3.20+ with presets
- vcpkg package manager
- Boost libraries: Asio, MultiIndex, Serialization, Filesystem, System, Tokenizer, Algorithm, Chrono, Program_options, Thread

## Build

```bash
# Configure (uses CMakePresets.json)
cmake --preset linux-default

# Build
cmake --build build

# Binary is at: build/minikvdb
```

Requires vcpkg installed at `$HOME/vcpkg`. Adjust `CMakePresets.json` if your path differs.

## Run Tests

```bash
cmake --preset linux-default
cmake --build build
ctest --test-dir build
```

## Usage

### REPL Mode (default)

```bash
./build/minikvdb
./build/minikvdb --db-dir ./mydb --max-size 500
```

### TCP Server Mode

```bash
./build/minikvdb --serve --port 12345
```

### Connect with nc

```bash
nc localhost 12345
```

Then type commands:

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

### Commands

| Command | Syntax | Description |
|---------|--------|-------------|
| `SET` | `SET key value [TTL]` | Set a key to a value. Optional TTL in seconds. |
| `GET` | `GET key` | Get value by key. |
| `DEL` | `DEL key` | Delete a key. |
| `EXPIRE` | `EXPIRE key TTL` | Set TTL (seconds) on an existing key. |
| `SIZE` | `SIZE` | Return number of records. |
| `DUMP` | `DUMP` | Save current state to snapshot file. |
| `QUIT` | `QUIT` | Exit. |

Values are auto-typed: integers, floats, or strings.

## License

This is an educational project. Use as you see fit.
