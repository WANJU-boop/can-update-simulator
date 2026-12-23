#include <iostream>
#include <string_view>

#include "replay.h"

namespace simulator {
namespace {
const char* describe(Decision decision) {
  switch (decision) {
    case Decision::kAccepted:
      return "accepted";
    case Decision::kFiltered:
      return "filtered";
    case Decision::kInvalidLength:
      return "invalid length";
    case Decision::kWrongBlock:
      return "unexpected block";
    case Decision::kFull:
      return "insufficient space";
    case Decision::kInvalidId:
      return "invalid identifier";
  }
  return "unknown";
}
}  // namespace

int run(int argc, char** argv) {
  const std::string_view scenario = argc > 1 ? argv[1] : "heartbeat";
  const bool control = argc == 3 && std::string_view(argv[2]) == "--control";
  for (const auto& trace : kTraces) {
    if (scenario != trace.name || (argc > 2 && !control)) {
      continue;
    }
    const auto mode = control ? Mode::kUnfilteredControl : Mode::kTwoIds;
    const auto result = replay(trace, mode, trace.count);
    for (std::size_t i = 0; i < trace.count; ++i) {
      std::cout << "0x" << std::hex << trace.frames[i].id << std::dec << "   "
                << describe(result.decisions[i]) << '\n';
    }
    std::cout << "Buffer   ";
    for (std::size_t i = 0; i < result.buffer.size(); ++i) {
      std::cout << static_cast<char>(result.buffer.byte_at(i));
    }
    const bool match = result.buffer.matches(kReference);
    std::cout << (match ? "   MATCH\n" : "   MISMATCH\n");
    return match ? 0 : 1;
  }
  std::cerr << "Usage: can_sim [heartbeat|clean|duplicate|short|missing] [--control]\n";
  return 2;
}
}  // namespace simulator

int main(int argc, char** argv) { return simulator::run(argc, argv); }
