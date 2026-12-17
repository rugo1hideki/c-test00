#include <gtest/gtest.h>

#include <cstdint>

#include "ring_input.hpp"

namespace {

using ring::Input;

void feed(Input& input, std::uint16_t raw, std::uint32_t count) {
    for (std::uint32_t i = 0U; i < count; ++i) {
        ring::input_update(input, raw);
    }
}

TEST(RingInput, InitStartsNeutral) {
    Input input{};
    ring::input_init(input, 2048U);

    EXPECT_EQ(input.center_raw, 2048U);
    EXPECT_EQ(input.filtered_raw, 2048U);
    EXPECT_EQ(input.bend, 0);
    EXPECT_EQ(input.state, RING_STATE_NEUTRAL);
    EXPECT_FALSE(input.state_changed);

    ring::input_update(input, 2048U);
    EXPECT_EQ(input.filtered_raw, 2048U);
    EXPECT_EQ(input.bend, 0);
    EXPECT_EQ(input.state, RING_STATE_NEUTRAL);
    EXPECT_FALSE(input.state_changed);
}

TEST(RingInput, FilterRejectsSingleSpike) {
    Input input{};
    ring::input_init(input, 2048U);

    /* One huge spike is averaged with 7 neutral samples: (7*2048 + 4095)/8 = 2303. */
    ring::input_update(input, 4095U);
    EXPECT_EQ(input.filtered_raw, 2303U);
    EXPECT_EQ(input.bend, 124);
    EXPECT_EQ(input.state, RING_STATE_NEUTRAL);

    /* Returning to neutral clears the filter. */
    feed(input, 2048U, RING_FILTER_WINDOW);
    EXPECT_EQ(input.filtered_raw, 2048U);
    EXPECT_EQ(input.bend, 0);
    EXPECT_EQ(input.state, RING_STATE_NEUTRAL);
}

TEST(RingInput, SqueezeEnterAndHysteresis) {
    Input input{};
    ring::input_init(input, 2048U);

    /* After 6 samples of 1248: filtered = 1448, bend = -292 -> still neutral. */
    feed(input, 1248U, 6U);
    EXPECT_EQ(input.filtered_raw, 1448U);
    EXPECT_EQ(input.bend, -292);
    EXPECT_EQ(input.state, RING_STATE_NEUTRAL);
    EXPECT_FALSE(input.state_changed);

    /* 7th sample: filtered = 1348, bend = -341 -> enters SQUEEZE. */
    ring::input_update(input, 1248U);
    EXPECT_EQ(input.filtered_raw, 1348U);
    EXPECT_EQ(input.bend, -341);
    EXPECT_EQ(input.state, RING_STATE_SQUEEZE);
    EXPECT_TRUE(input.state_changed);

    /* 8th sample is stable: state_changed clears. */
    ring::input_update(input, 1248U);
    EXPECT_EQ(input.filtered_raw, 1248U);
    EXPECT_EQ(input.state, RING_STATE_SQUEEZE);
    EXPECT_FALSE(input.state_changed);

    /* Settle at 1548: bend -244 is below ENTER but stays SQUEEZE (hysteresis). */
    feed(input, 1548U, RING_FILTER_WINDOW);
    EXPECT_EQ(input.filtered_raw, 1548U);
    EXPECT_EQ(input.bend, -244);
    EXPECT_EQ(input.state, RING_STATE_SQUEEZE);

    /* Settle at 1848: bend -97 > -120 -> releases to NEUTRAL. */
    feed(input, 1848U, RING_FILTER_WINDOW);
    EXPECT_EQ(input.filtered_raw, 1848U);
    EXPECT_EQ(input.bend, -97);
    EXPECT_EQ(input.state, RING_STATE_NEUTRAL);
}

TEST(RingInput, PullEnterAndHysteresis) {
    Input input{};
    ring::input_init(input, 2048U);

    feed(input, 2548U, RING_FILTER_WINDOW);
    EXPECT_EQ(input.bend, 244);
    EXPECT_EQ(input.state, RING_STATE_NEUTRAL);

    feed(input, 2848U, RING_FILTER_WINDOW);
    EXPECT_EQ(input.bend, 390);
    EXPECT_EQ(input.state, RING_STATE_PULL);
    EXPECT_FALSE(input.state_changed); /* transition happened earlier during the feed */

    feed(input, 2548U, RING_FILTER_WINDOW);
    EXPECT_EQ(input.bend, 244);
    EXPECT_EQ(input.state, RING_STATE_PULL); /* hysteresis keeps PULL */

    feed(input, 2248U, RING_FILTER_WINDOW);
    EXPECT_EQ(input.bend, 97);
    EXPECT_EQ(input.state, RING_STATE_NEUTRAL);
}

TEST(RingInput, DirectSqueezeToPull) {
    Input input{};
    ring::input_init(input, 2048U);

    feed(input, 1248U, RING_FILTER_WINDOW);
    EXPECT_EQ(input.state, RING_STATE_SQUEEZE);

    feed(input, 2848U, RING_FILTER_WINDOW);
    EXPECT_EQ(input.state, RING_STATE_PULL);
}

TEST(RingInput, BendIsClampedToRange) {
    Input low{};
    ring::input_init(low, 0U);
    feed(low, 4095U, RING_FILTER_WINDOW);
    EXPECT_EQ(low.bend, RING_BEND_MAX);
    EXPECT_EQ(low.state, RING_STATE_PULL);

    Input high{};
    ring::input_init(high, 4000U);
    feed(high, 0U, RING_FILTER_WINDOW);
    EXPECT_EQ(high.bend, RING_BEND_MIN);
    EXPECT_EQ(high.state, RING_STATE_SQUEEZE);
}

TEST(RingInput, StateNames) {
    EXPECT_STREQ(ring::state_name(RING_STATE_NEUTRAL), "NEUTRAL");
    EXPECT_STREQ(ring::state_name(RING_STATE_SQUEEZE), "SQUEEZE");
    EXPECT_STREQ(ring::state_name(RING_STATE_PULL), "PULL");
    /* 3 is valid for this enum's range (0..3) but is not a named state. */
    const auto unknown = static_cast<RingState>(3);
    EXPECT_STREQ(ring::state_name(unknown), "UNKNOWN");
}

TEST(RingInput, CApiForwardsToCppImplementation) {
    RingInput input;
    ring_input_init(&input, 2048U);
    feed(input, 2848U, RING_FILTER_WINDOW);

    EXPECT_EQ(input.state, RING_STATE_PULL);
    EXPECT_EQ(input.bend, 390);
    EXPECT_STREQ(ring_state_name(input.state), "PULL");

    /* Invalid pointers are ignored instead of crashing. */
    ring_input_init(nullptr, 2048U);
    ring_input_update(nullptr, 4095U);
}

}  // namespace
