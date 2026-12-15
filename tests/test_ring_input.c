#include "ring_input.h"

#include <assert.h>
#include <stdio.h>

static void feed(RingInput *ring, uint16_t raw, uint32_t count) {
    for (uint32_t i = 0U; i < count; i++) {
        ring_input_update(ring, raw);
    }
}

static void test_neutral_center(void) {
    RingInput ring;
    ring_input_init(&ring, 2048U);
    assert(ring.state == RING_STATE_NEUTRAL);
    assert(!ring.state_changed);

    ring_input_update(&ring, 2048U);
    assert(ring.filtered_raw == 2048U);
    assert(ring.bend == 0);
    assert(ring.state == RING_STATE_NEUTRAL);
    assert(!ring.state_changed);
}

static void test_filter_rejects_single_spike(void) {
    RingInput ring;
    ring_input_init(&ring, 2048U);

    /* One huge spike is averaged with 7 neutral samples: (7*2048 + 4095)/8 = 2303. */
    ring_input_update(&ring, 4095U);
    assert(ring.filtered_raw == 2303U);
    assert(ring.bend == 124);
    assert(ring.state == RING_STATE_NEUTRAL);

    /* Returning to neutral clears the filter. */
    feed(&ring, 2048U, RING_FILTER_WINDOW);
    assert(ring.filtered_raw == 2048U);
    assert(ring.bend == 0);
    assert(ring.state == RING_STATE_NEUTRAL);
}

static void test_squeeze_enter_and_hysteresis(void) {
    RingInput ring;
    ring_input_init(&ring, 2048U);

    /* After 6 samples of 1248: filtered = 1448, bend = -292 -> still neutral. */
    feed(&ring, 1248U, 6U);
    assert(ring.filtered_raw == 1448U);
    assert(ring.bend == -292);
    assert(ring.state == RING_STATE_NEUTRAL);
    assert(!ring.state_changed);

    /* 7th sample: filtered = 1348, bend = -341 -> enters SQUEEZE. */
    ring_input_update(&ring, 1248U);
    assert(ring.filtered_raw == 1348U);
    assert(ring.bend == -341);
    assert(ring.state == RING_STATE_SQUEEZE);
    assert(ring.state_changed);

    /* 8th sample is stable: state_changed clears. */
    ring_input_update(&ring, 1248U);
    assert(ring.filtered_raw == 1248U);
    assert(ring.state == RING_STATE_SQUEEZE);
    assert(!ring.state_changed);

    /* Settle at 1548: bend -244 is below ENTER but stays SQUEEZE (hysteresis). */
    feed(&ring, 1548U, RING_FILTER_WINDOW);
    assert(ring.filtered_raw == 1548U);
    assert(ring.bend == -244);
    assert(ring.state == RING_STATE_SQUEEZE);

    /* Settle at 1848: bend -97 > -120 -> releases to NEUTRAL. */
    feed(&ring, 1848U, RING_FILTER_WINDOW);
    assert(ring.filtered_raw == 1848U);
    assert(ring.bend == -97);
    assert(ring.state == RING_STATE_NEUTRAL);
}

static void test_pull_enter_and_hysteresis(void) {
    RingInput ring;
    ring_input_init(&ring, 2048U);

    feed(&ring, 2548U, RING_FILTER_WINDOW);
    assert(ring.bend == 244);
    assert(ring.state == RING_STATE_NEUTRAL);

    feed(&ring, 2848U, RING_FILTER_WINDOW);
    assert(ring.bend == 390);
    assert(ring.state == RING_STATE_PULL);
    assert(!ring.state_changed); /* transition happened earlier during the feed */

    feed(&ring, 2548U, RING_FILTER_WINDOW);
    assert(ring.bend == 244);
    assert(ring.state == RING_STATE_PULL); /* hysteresis keeps PULL */

    feed(&ring, 2248U, RING_FILTER_WINDOW);
    assert(ring.bend == 97);
    assert(ring.state == RING_STATE_NEUTRAL);
}

static void test_direct_squeeze_to_pull(void) {
    RingInput ring;
    ring_input_init(&ring, 2048U);

    feed(&ring, 1248U, RING_FILTER_WINDOW);
    assert(ring.state == RING_STATE_SQUEEZE);

    feed(&ring, 2848U, RING_FILTER_WINDOW);
    assert(ring.state == RING_STATE_PULL);
}

static void test_clamp_to_bend_range(void) {
    RingInput low;
    ring_input_init(&low, 0U);
    feed(&low, 4095U, RING_FILTER_WINDOW);
    assert(low.bend == RING_BEND_MAX);
    assert(low.state == RING_STATE_PULL);

    RingInput high;
    ring_input_init(&high, 4000U);
    feed(&high, 0U, RING_FILTER_WINDOW);
    assert(high.bend == RING_BEND_MIN);
    assert(high.state == RING_STATE_SQUEEZE);
}

static void test_state_names(void) {
    assert(ring_state_name(RING_STATE_NEUTRAL)[0] == 'N');
    assert(ring_state_name(RING_STATE_SQUEEZE)[0] == 'S');
    assert(ring_state_name(RING_STATE_PULL)[0] == 'P');
}

int main(void) {
    test_neutral_center();
    test_filter_rejects_single_spike();
    test_squeeze_enter_and_hysteresis();
    test_pull_enter_and_hysteresis();
    test_direct_squeeze_to_pull();
    test_clamp_to_bend_range();
    test_state_names();
    printf("RingConController ring_input tests PASSED!\n");
    return 0;
}
