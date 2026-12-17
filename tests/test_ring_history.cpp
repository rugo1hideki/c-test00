#include <gtest/gtest.h>

#include <cstdint>

#include "ring_history.h"
#include "ring_history.hpp"

namespace {

using ring::History;
using ring::HistorySample;

TEST(RingHistory, EmptyWindowHasZeroStats) {
    History history{};

    EXPECT_EQ(ring::history_size(history), 0U);
    EXPECT_EQ(ring::history_average_bend(history), 0);
    EXPECT_EQ(ring::history_peak_swing(history), 0U);
}

TEST(RingHistory, PushFillsUpToCapacityAndKeepsOrder) {
    History history{};
    ring::HistorySample s{};

    for (std::uint16_t i = 0U; i < 10U; ++i) {
        s.bend = static_cast<std::int16_t>(i);
        s.swing_dps = static_cast<std::uint16_t>(i * 10U);
        ring::history_push(history, s);
        EXPECT_EQ(ring::history_size(history), static_cast<std::size_t>(i) + 1U);
    }

    EXPECT_FALSE(history.full());
    EXPECT_EQ(history[0].bend, 0);
    EXPECT_EQ(history[9].bend, 9);
    EXPECT_EQ(history[9].swing_dps, 90U);
}

TEST(RingHistory, FullWindowDropsOldestSamples) {
    History history{};

    /* 30 samples into a 25-slot window: logical indices 0..24 hold values 5..29. */
    for (std::uint16_t i = 0U; i < 30U; ++i) {
        const std::int16_t bend = static_cast<std::int16_t>(-100 + i * 10);
        ring::history_push(history, HistorySample{bend, static_cast<std::uint16_t>(i)});
    }

    ASSERT_EQ(ring::history_size(history), ring::kHistoryCapacity);
    EXPECT_TRUE(history.full());
    EXPECT_EQ(history[0].bend, -50);   /* sample 5, not sample 0 */
    EXPECT_EQ(history[24].bend, 190);  /* sample 29 */
    EXPECT_EQ(history[0].swing_dps, 5U);
    EXPECT_EQ(history[24].swing_dps, 29U);
}

TEST(RingHistory, AverageBendUsesOnlyCurrentWindow) {
    History history{};

    /* Put 10 samples of +1000 first; they must be evicted by the 25 newer ones. */
    for (int i = 0; i < 10; ++i) {
        ring::history_push(history, HistorySample{1000, 0U});
    }
    for (int i = 0; i < 25; ++i) {
        ring::history_push(history, HistorySample{-200, 0U});
    }

    EXPECT_EQ(ring::history_average_bend(history), -200);
}

TEST(RingHistory, AverageBendRoundsTowardZeroAndHandlesNegatives) {
    History history{};
    ring::history_push(history, HistorySample{-50, 0U});
    ring::history_push(history, HistorySample{-20, 0U});
    EXPECT_EQ(ring::history_average_bend(history), -35);

    ring::history_push(history, HistorySample{1, 0U});
    /* (-50 - 20 + 1) / 3 = -69 / 3 = -23 */
    EXPECT_EQ(ring::history_average_bend(history), -23);

    ring::history_clear(history);
    ring::history_push(history, HistorySample{-1, 0U});
    ring::history_push(history, HistorySample{0, 0U});
    /* Integer division truncates toward zero: -1 / 2 == 0. */
    EXPECT_EQ(ring::history_average_bend(history), 0);
}

TEST(RingHistory, PeakSwingFindsMaximumAndForgetsEvictedPeak) {
    History history{};
    ring::history_push(history, HistorySample{0, 10U});
    ring::history_push(history, HistorySample{0, 300U});
    ring::history_push(history, HistorySample{0, 40U});
    EXPECT_EQ(ring::history_peak_swing(history), 300U);

    /* Push enough samples to evict the 300 deg/s peak. */
    for (int i = 0; i < 25; ++i) {
        ring::history_push(history, HistorySample{0, 50U});
    }
    EXPECT_EQ(ring::history_peak_swing(history), 50U);
}

TEST(RingHistory, ClearResetsWindow) {
    History history{};
    ring::history_push(history, HistorySample{123, 456U});
    ring::history_clear(history);

    EXPECT_EQ(ring::history_size(history), 0U);
    EXPECT_EQ(ring::history_average_bend(history), 0);
    EXPECT_EQ(ring::history_peak_swing(history), 0U);
}

TEST(RingHistory, CApiUsesStaticWindow) {
    ring_history_reset();
    EXPECT_EQ(ring_history_count(), 0U);
    EXPECT_EQ(ring_history_avg_bend(), 0);
    EXPECT_EQ(ring_history_peak_swing(), 0U);

    ring_history_add(100, 20U);
    ring_history_add(-300, 80U);
    ring_history_add(200, 40U);

    EXPECT_EQ(ring_history_count(), 3U);
    /* (100 - 300 + 200) / 3 == 0 */
    EXPECT_EQ(ring_history_avg_bend(), 0);
    EXPECT_EQ(ring_history_peak_swing(), 80U);

    ring_history_reset();
    EXPECT_EQ(ring_history_count(), 0U);
}

} // namespace
