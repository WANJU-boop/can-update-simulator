#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace simulator {
constexpr std::uint16_t kBroadcast = 0x130;
constexpr std::uint16_t kLocal = 0x245;
constexpr std::size_t kFrameCapacity = 8;
constexpr std::size_t kImageCapacity = 32;

// Synthetic standard frames only. Byte zero is the block number.
struct Frame {
  std::uint16_t id;
  std::uint8_t length;
  std::array<std::uint8_t, kFrameCapacity> bytes;
};

enum class Decision { kAccepted, kFiltered, kInvalidLength, kWrongBlock, kFull, kInvalidId };
enum class Mode { kTwoIds, kUnfilteredControl };

class Receiver final {
 public:
  explicit Receiver(Mode mode = Mode::kTwoIds) : mode_(mode) {}
  Decision receive(const Frame& frame);
  std::size_t size() const { return size_; }
  std::uint8_t byte_at(std::size_t index) const { return index < size_ ? image_[index] : 0; }

  template <std::size_t N>
  bool matches(const std::array<std::uint8_t, N>& expected) const {
    if (size_ != N) {
      return false;
    }
    for (std::size_t i = 0; i < N; ++i) {
      if (image_[i] != expected[i]) {
        return false;
      }
    }
    return true;
  }

 private:
  Mode mode_;
  std::array<std::uint8_t, kImageCapacity> image_{};
  std::size_t size_ = 0;
  std::uint8_t next_block_ = 0;
};
}  // namespace simulator
