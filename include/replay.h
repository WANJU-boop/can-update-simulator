#pragma once

#include "receiver.h"

namespace simulator {
constexpr std::array<std::uint8_t, 8> kReference{'L', 'A', 'B', '-', 'D', 'E', 'M', 'O'};
constexpr std::size_t kMaxFrames = 4;

struct Trace {
  const char* name;
  std::size_t count;
  std::array<Frame, kMaxFrames> frames;
};

struct Replay {
  Receiver buffer;
  std::array<Decision, kMaxFrames> decisions{};
};

constexpr std::size_t kTraceCount = 5;
extern const std::array<Trace, kTraceCount> kTraces;
Replay replay(const Trace& trace, Mode mode, std::size_t steps);
}  // namespace simulator
