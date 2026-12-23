#include "receiver.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include "replay.h"

namespace simulator {
namespace {
TEST(Receiver, AcceptsBroadcastAndLocal) {
  Receiver buffer;
  EXPECT_EQ(buffer.receive({kBroadcast, 2, {0, 'A'}}), Decision::kAccepted);
  EXPECT_EQ(buffer.receive({kLocal, 2, {1, 'B'}}), Decision::kAccepted);
  EXPECT_TRUE(buffer.matches(std::array<std::uint8_t, 2>{'A', 'B'}));
}
TEST(Receiver, RejectsEveryOtherStandardId) {
  for (std::uint16_t id = 0; id <= 0x7ff; ++id) {
    if (id != kLocal && id != kBroadcast) {
      Receiver buffer;
      ASSERT_EQ(buffer.receive({id, 2, {0, 'A'}}), Decision::kFiltered);
      ASSERT_EQ(buffer.size(), 0U);
    }
  }
}
TEST(Receiver, RejectsIdentifierOutsideStandardRange) {
  Receiver buffer(Mode::kUnfilteredControl);
  EXPECT_EQ(buffer.receive({0x800, 2, {0, 'A'}}), Decision::kInvalidId);
}
TEST(Receiver, HandlesBadLengthsWithoutAdvancing) {
  Receiver buffer;
  for (const auto length : std::array<std::uint8_t, 4>{0, 1, 9, 255}) {
    EXPECT_EQ(buffer.receive({kLocal, length, {0}}), Decision::kInvalidLength);
  }
  EXPECT_EQ(buffer.receive({kLocal, 2, {0, 'Z'}}), Decision::kAccepted);
  EXPECT_EQ(buffer.size(), 1U);
}
TEST(Receiver, RejectsFutureBlockWithoutChangingBuffer) {
  Receiver buffer;
  EXPECT_EQ(buffer.receive({kLocal, 5, {1, 'D', 'E', 'M', 'O'}}), Decision::kWrongBlock);
  EXPECT_EQ(buffer.size(), 0U);
  EXPECT_EQ(buffer.receive({kBroadcast, 2, {0, 'L'}}), Decision::kAccepted);
}
TEST(Receiver, FullBlockOrNothingAtCapacity) {
  Receiver buffer;
  for (std::uint8_t block = 0; block < 4; ++block) {
    ASSERT_EQ(buffer.receive({kLocal, 8, {block, 1, 2, 3, 4, 5, 6, 7}}), Decision::kAccepted);
  }
  ASSERT_EQ(buffer.size(), 28U);
  EXPECT_EQ(buffer.receive({kLocal, 6, {4, 1, 2, 3, 4, 5}}), Decision::kFull);
  EXPECT_EQ(buffer.size(), 28U);
  EXPECT_EQ(buffer.receive({kLocal, 5, {4, 9, 8, 7, 6}}), Decision::kAccepted);
  EXPECT_EQ(buffer.size(), kImageCapacity);
  EXPECT_EQ(buffer.byte_at(31), 6);
  EXPECT_EQ(buffer.receive({kLocal, 2, {5, 0}}), Decision::kFull);
}
TEST(Receiver, ComparesContentAndSize) {
  Receiver buffer;
  buffer.receive({kLocal, 3, {0, 1, 2}});
  EXPECT_FALSE(buffer.matches(std::array<std::uint8_t, 1>{1}));
  EXPECT_FALSE(buffer.matches(std::array<std::uint8_t, 2>{1, 3}));
  EXPECT_FALSE(buffer.matches(std::array<std::uint8_t, 3>{1, 2, 0}));
}
TEST(Replay, FiltersHeartbeatAndMatchesImage) {
  auto run = replay(kTraces[0], Mode::kTwoIds, 3);
  EXPECT_EQ(run.decisions[1], Decision::kFiltered);
  EXPECT_TRUE(run.buffer.matches(kReference));
}
TEST(Replay, SameTraceWithoutFilteringMismatches) {
  auto run = replay(kTraces[0], Mode::kUnfilteredControl, 3);
  EXPECT_EQ(run.decisions[1], Decision::kAccepted);
  EXPECT_EQ(run.decisions[2], Decision::kWrongBlock);
  EXPECT_FALSE(run.buffer.matches(kReference));
  EXPECT_EQ(run.buffer.byte_at(4), 'B');
}
TEST(Replay, CleanTrafficNeedsNoRetries) {
  EXPECT_TRUE(replay(kTraces[1], Mode::kTwoIds, 2).buffer.matches(kReference));
}
TEST(Replay, DuplicateDoesNotAdvance) {
  auto run = replay(kTraces[2], Mode::kTwoIds, 3);
  EXPECT_EQ(run.decisions[1], Decision::kWrongBlock);
  EXPECT_TRUE(run.buffer.matches(kReference));
}
TEST(Replay, ShortFrameDoesNotAdvance) {
  auto run = replay(kTraces[3], Mode::kTwoIds, 3);
  EXPECT_EQ(run.decisions[1], Decision::kInvalidLength);
  EXPECT_TRUE(run.buffer.matches(kReference));
}
TEST(Replay, MissingLastBlockIsIncomplete) {
  auto run = replay(kTraces[4], Mode::kTwoIds, 100);
  EXPECT_EQ(run.buffer.size(), 4U);
  EXPECT_FALSE(run.buffer.matches(kReference));
}
TEST(Replay, PartialReplayStopsBeforeLastBlock) {
  EXPECT_EQ(replay(kTraces[0], Mode::kTwoIds, 0).buffer.size(), 0U);
  EXPECT_EQ(replay(kTraces[0], Mode::kTwoIds, 2).buffer.size(), 4U);
}
}  // namespace
}  // namespace simulator
