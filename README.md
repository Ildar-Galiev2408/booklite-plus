# BookLite+

BookLite+ is a C++17 command-line application for live monitoring, replaying, and analysing the BTC/USDT order book using Binance market data.

It has three modes:
- **live** — reconstructs a local order book from a Binance REST snapshot plus WebSocket depth updates and logs updates to disk;
- **replay** — replays previously logged depth events at a configurable speed;
- **stats** — reconstructs the logged book and reports final spread, depth, and imbalance statistics.

## Synchronisation model

Live mode follows the Binance spot-market local order-book model:

1. Open the BTC/USDT depth WebSocket stream.
2. Fetch a REST depth snapshot.
3. Discard stream events already covered by the snapshot.
4. Require the first useful stream event to bridge `lastUpdateId + 1`.
5. Apply subsequent depth events in sequence.
6. If an update gap is detected, fetch a fresh snapshot and replace the local book before continuing.

Snapshot replacement is atomic at the `OrderBook` level, so stale price levels from an older snapshot are not retained after a resynchronisation.

## Features

- Binance BTC/USDT WebSocket depth stream (`@depth@100ms`)
- REST snapshot synchronisation and gap recovery
- Local bid/ask reconstruction
- Event logging
- Replay at configurable speed
- Final spread, depth, and order-book imbalance statistics
- Small unit-test suite for core `OrderBook` behaviour

## Tech stack

- C++17
- Boost.Asio / Boost.Beast
- OpenSSL
- libcurl
- nlohmann/json
- CMake

## Build

Dependencies must be installed so CMake can find Boost, OpenSSL, and CURL. On Windows, the simplest setup is vcpkg.

### Windows with vcpkg

From a Developer PowerShell / terminal, install dependencies once:

```powershell
vcpkg install boost-system:x64-windows boost-thread:x64-windows openssl:x64-windows curl:x64-windows
```

Then configure and build from the repository root:

```powershell
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

Run tests:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

Run BookLite+:

```powershell
.\build\Release\BookLite.exe live
.\build\Release\BookLite.exe replay book_events.csv 1.0
.\build\Release\BookLite.exe stats book_events.csv
```

If your generator puts `BookLite.exe` directly inside `build` rather than `build\Release`, run it from that location instead.

### Linux/macOS

After installing Boost, OpenSSL, CURL, and CMake through your package manager:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure

./build/BookLite live
./build/BookLite replay book_events.csv 1.0
./build/BookLite stats book_events.csv
```

## Project layout

```text
BookLite/
├── src/
│   ├── BinanceWebSocketClient.cpp/h
│   ├── CLIStats.cpp/h
│   ├── EventLogger.cpp/h
│   ├── OrderBook.cpp/h
│   ├── ReplayTool.cpp/h
│   ├── json.hpp
│   └── main.cpp
├── tests/
│   └── OrderBookTests.cpp
├── sample_update.json
├── .gitignore
├── CMakeLists.txt
└── README.md
```

`book_events.csv` is runtime output and is intentionally ignored by Git.

## Current limitations

- Prices and quantities are represented as `double`; a production trading system would normally use fixed-point or integer tick/lot representations.
- The statistics mode reports statistics for the reconstructed final book rather than a full time-series analysis.
- Replay timing is limited by the timestamp precision stored by the current logger.
- This is an educational/portfolio implementation, not production trading infrastructure.

## License

MIT License

## Author

**Ildar Galiev**  
[GitHub](https://github.com/Ildar-Galiev2408)
