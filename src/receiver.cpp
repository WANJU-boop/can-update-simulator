#include "receiver.h"

namespace simulator {
Decision Receiver::receive(const Frame& frame) {
  constexpr std::uint16_t kMaxStandardId = 0x7ff;
  if (frame.id > kMaxStandardId) {
    return Decision::kInvalidId;
  }
  if (mode_ == Mode::kTwoIds && frame.id != kLocal && frame.id != kBroadcast) {
    return Decision::kFiltered;
  }
  if (frame.length < 2 || frame.length > frame.bytes.size()) {
    return Decision::kInvalidLength;
  }
  if (frame.bytes[0] != next_block_) {
    return Decision::kWrongBlock;
  }
  const std::size_t count = frame.length - 1U;
  if (count > image_.size() - size_) {
    return Decision::kFull;
  }

  // Validate the whole block before mutating the image or advancing its sequence.
  for (std::size_t i = 0; i < count; ++i) {
    image_[size_++] = frame.bytes[i + 1];
  }
  ++next_block_;
  return Decision::kAccepted;
}
}  // namespace simulator
