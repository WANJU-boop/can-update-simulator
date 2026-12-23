# CAN update simulator

[![C++ tests](https://github.com/WANJU-boop/can-update-simulator/actions/workflows/ci.yml/badge.svg)](https://github.com/WANJU-boop/can-update-simulator/actions/workflows/ci.yml)
[Try it in your browser](https://wanju-luo.pages.dev/#can-simulator)

How can an eight-byte buffer have the right length and still contain the wrong data?
This C++17 desktop model runs the same short trace with and without an identifier filter.
The browser demo runs the same receiver compiled to WebAssembly.

| Step | Simulated traffic | Two accepted IDs | Unfiltered control |
| --- | --- | --- | --- |
| 1 | Broadcast block 0 | Append `LAB-` | Append `LAB-` |
| 2 | Unrelated heartbeat | Ignore | Append `BEAT` |
| 3 | Local block 1 | Append `DEMO` | Reject repeated block number |
| Result | Compare with `LAB-DEMO` | Match | Mismatch |

The heartbeat has a first byte that happens to equal the next block number.
All identifiers, payloads and rules here are invented for the exercise. Only an in-memory buffer is involved. There is no CAN interface, device access, onboard software or flash writing.

## Build and test

Use a C++17 compiler and CMake 3.24 or later. The first test build downloads a pinned GoogleTest archive. Set `-DBUILD_TESTING=OFF` for a standalone offline CLI build.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/can_sim heartbeat
./build/can_sim heartbeat --control
```

The last command deliberately exits with code 1. A match returns 0, a mismatch returns 1 and an invalid invocation returns 2. On macOS with Homebrew LLVM you can select a compatible compiler on a fresh build by setting `CXX="$(brew --prefix llvm)/bin/clang++"` before configuration.

## Inspect the receiver

[Receiver](src/receiver.cpp) checks the 11-bit identifier, allowed IDs, synthetic payload length, block order and remaining capacity before appending any bytes. Byte zero holds the sequence number. The other one to seven bytes are data. Rejection leaves the sequence and buffer unchanged. [Replay](src/replay.cpp) defines five deterministic scenarios. [GoogleTest cases](tests/receiver_test.cpp) cover rejected frames, boundary lengths, missing data, capacity and valid retries.

| CLI argument | Expected result with filtering |
| --- | --- |
| `heartbeat` | Ignore the other node and complete the image |
| `clean` | Accept both blocks |
| `duplicate` | Reject the duplicate and continue |
| `short` | Reject a block with no data and continue |
| `missing` | Detect an incomplete image |

This controlled example compares every byte against a known reference. It does not model bus timing, arbitration, physical faults or deployment to hardware. A matching identifier alone cannot establish the validity of a payload.

## Rebuild the browser module

With Zig 0.14.1 and Node.js 20 or newer, run from the repository root.

```sh
sh tools/build_web.sh
node tests/web_check.mjs simulator.wasm
```

The browser adapter in [web.cpp](src/web.cpp) exposes the frame table, decisions, expected bytes and assembled image. Each replay starts from an empty buffer, so stepping backward always reconstructs the same state. The web check exercises both modes of each trace.
