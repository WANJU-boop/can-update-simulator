#include "replay.h"

namespace simulator {
namespace {
constexpr Frame kFirst{kBroadcast, 5, {0, 'L', 'A', 'B', '-'}};
constexpr Frame kLast{kLocal, 5, {1, 'D', 'E', 'M', 'O'}};
// The unrelated status message happens to share the next block number.
constexpr Frame kStatus{0x530, 5, {1, 'B', 'E', 'A', 'T'}};
constexpr Frame kShort{kLocal, 1, {1}};
}  // namespace

const std::array<Trace, kTraceCount> kTraces{{
    {"heartbeat", 3, {kFirst, kStatus, kLast}},
    {"clean", 2, {kFirst, kLast}},
    {"duplicate", 3, {kFirst, kFirst, kLast}},
    {"short", 3, {kFirst, kShort, kLast}},
    {"missing", 1, {kFirst}},
}};

Replay replay(const Trace& trace, Mode mode, std::size_t steps) {
  Replay run{Receiver(mode)};
  for (std::size_t i = 0; i < steps && i < trace.count && i < kMaxFrames; ++i) {
    run.decisions[i] = run.buffer.receive(trace.frames[i]);
  }
  return run;
}
}  // namespace simulator
