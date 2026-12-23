#!/bin/sh
set -eu
# Run from the project root with Zig 0.14.1 on PATH or set ZIG.
"${ZIG:-zig}" c++ -std=c++17 -target wasm32-wasi -Oz -fno-exceptions -fno-rtti -Iinclude \
  src/receiver.cpp src/replay.cpp src/web.cpp -mexec-model=reactor -Wl,--strip-all \
  -Wl,--export=simulate -Wl,--export=frame_id -Wl,--export=frame_byte \
  -Wl,--export=decision -Wl,--export=image_byte -Wl,--export=reference_byte \
  -Wl,--export=matches -o "${1:-simulator.wasm}"
