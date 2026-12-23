#include "replay.h"

namespace simulator {
namespace {
const Trace* trace = &kTraces[0];
Replay result{Receiver{}};
}  // namespace

// A new replay for each slider position keeps backward stepping deterministic.
extern "C" {
int simulate(unsigned index, unsigned control, unsigned steps) {
  if (index >= kTraces.size()) {
    return -1;
  }
  trace = &kTraces[index];
  result = replay(*trace, control ? Mode::kUnfilteredControl : Mode::kTwoIds, steps);
  return static_cast<int>(trace->count);
}
int frame_id(unsigned row) { return row < trace->count ? trace->frames[row].id : -1; }
int frame_byte(unsigned row, unsigned i) {
  return row < trace->count && i < trace->frames[row].length && i < kFrameCapacity
             ? trace->frames[row].bytes[i]
             : -1;
}
int decision(unsigned row) {
  return row < trace->count ? static_cast<int>(result.decisions[row]) : -1;
}
int image_byte(unsigned i) { return i < result.buffer.size() ? result.buffer.byte_at(i) : -1; }
int reference_byte(unsigned i) { return i < kReference.size() ? kReference[i] : -1; }
int matches() { return result.buffer.matches(kReference); }
}
}  // namespace simulator
