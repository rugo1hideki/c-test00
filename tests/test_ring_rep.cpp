#include <gtest/gtest.h>

#include <cstdint>

#include "ring_rep.hpp"

namespace {

using ring::RepCounter;

TEST(RingRep, SqueezeStartEndAndRepCount) {
    RepCounter reps{};
    ring::rep_init(reps);

    EXPECT_EQ(ring::rep_update(reps, RING_STATE_NEUTRAL, 0U), RING_EVENT_NONE);
    EXPECT_EQ(reps.completed_reps, 0U);
    EXPECT_FALSE(reps.squeeze_active);

    EXPECT_EQ(ring::rep_update(reps, RING_STATE_SQUEEZE, 100U),
              RING_EVENT_SQUEEZE_START);
    EXPECT_TRUE(reps.squeeze_active);
    EXPECT_EQ(reps.completed_reps, 0U);

    EXPECT_EQ(ring::rep_update(reps, RING_STATE_SQUEEZE, 200U), RING_EVENT_NONE);
    EXPECT_EQ(reps.completed_reps, 0U);

    EXPECT_EQ(ring::rep_update(reps, RING_STATE_NEUTRAL, 300U),
              RING_EVENT_SQUEEZE_END);
    EXPECT_FALSE(reps.squeeze_active);
    EXPECT_EQ(reps.completed_reps, 1U);
    EXPECT_EQ(reps.squeeze_hold_ms, 200U);
}

TEST(RingRep, TwoRepsAndPullDoesNotCount) {
    RepCounter reps{};
    ring::rep_init(reps);

    EXPECT_EQ(ring::rep_update(reps, RING_STATE_PULL, 10U), RING_EVENT_NONE);
    EXPECT_EQ(ring::rep_update(reps, RING_STATE_NEUTRAL, 20U), RING_EVENT_NONE);
    EXPECT_EQ(reps.completed_reps, 0U);

    EXPECT_EQ(ring::rep_update(reps, RING_STATE_SQUEEZE, 500U),
              RING_EVENT_SQUEEZE_START);
    EXPECT_EQ(ring::rep_update(reps, RING_STATE_PULL, 650U),
              RING_EVENT_SQUEEZE_END);
    EXPECT_EQ(reps.completed_reps, 1U);
    EXPECT_EQ(reps.squeeze_hold_ms, 150U);

    EXPECT_EQ(ring::rep_update(reps, RING_STATE_SQUEEZE, 800U),
              RING_EVENT_SQUEEZE_START);
    EXPECT_EQ(ring::rep_update(reps, RING_STATE_NEUTRAL, 900U),
              RING_EVENT_SQUEEZE_END);
    EXPECT_EQ(reps.completed_reps, 2U);
    EXPECT_EQ(reps.squeeze_hold_ms, 100U);
}

TEST(RingRep, TimeWrapAround) {
    RepCounter reps{};
    ring::rep_init(reps);

    EXPECT_EQ(ring::rep_update(reps, RING_STATE_SQUEEZE, 0xFFFFFFF0UL),
              RING_EVENT_SQUEEZE_START);
    EXPECT_EQ(ring::rep_update(reps, RING_STATE_NEUTRAL, 0x00000010UL),
              RING_EVENT_SQUEEZE_END);
    EXPECT_EQ(reps.completed_reps, 1U);
    EXPECT_EQ(reps.squeeze_hold_ms, 0x20UL);  /* 32 ms across wrap */
}

TEST(RingRep, EventNames) {
    EXPECT_STREQ(ring::event_name(RING_EVENT_SQUEEZE_START), "SQUEEZE_START");
    EXPECT_STREQ(ring::event_name(RING_EVENT_SQUEEZE_END), "SQUEEZE_END");
    EXPECT_STREQ(ring::event_name(RING_EVENT_NONE), "NONE");
    volatile int unknown = 99;  /* runtime value: avoids -Wconversion on the cast */
    EXPECT_STREQ(ring::event_name(static_cast<RingEvent>(unknown)), "NONE");
}

TEST(RingRep, CApiForwardsToCppImplementation) {
    RingRepCounter reps;
    ring_rep_init(&reps);

    EXPECT_EQ(ring_rep_update(&reps, RING_STATE_SQUEEZE, 100U),
              RING_EVENT_SQUEEZE_START);
    EXPECT_EQ(ring_rep_update(&reps, RING_STATE_NEUTRAL, 350U),
              RING_EVENT_SQUEEZE_END);
    EXPECT_EQ(reps.completed_reps, 1U);
    EXPECT_EQ(reps.squeeze_hold_ms, 250U);
    EXPECT_STREQ(ring_event_name(RING_EVENT_SQUEEZE_END), "SQUEEZE_END");

    /* Invalid pointers are ignored instead of crashing. */
    ring_rep_init(nullptr);
    EXPECT_EQ(ring_rep_update(nullptr, RING_STATE_SQUEEZE, 0U), RING_EVENT_NONE);
}

} // namespace
