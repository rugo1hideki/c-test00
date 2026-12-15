#include "ring_input.h"

#include <assert.h>
#include <stdio.h>

static void test_neutral_center(void) {
    RingInput ring;
    ring_input_init(&ring, 2048U);
    assert(ring.state == RING_STATE_NEUTRAL);
    assert(!ring.state_changed);

    ring_input_update(&ring, 2048U);
    assert(ring.bend == 0);
    assert(ring.state == RING_STATE_NEUTRAL);
    assert(!ring.state_changed);
}

static void test_squeeze_enter_and_hysteresis(void) {
    RingInput ring;
    ring_input_init(&ring, 2048U);

    /* Slight deflection inside dead zone: stays neutral. */
    ring_input_update(&ring, 1848U); /* delta -200 -> bend -97 */
    assert(ring.bend == -97);
    assert(ring.state == RING_STATE_NEUTRAL);
    assert(!ring.state_changed);

    /* Strong left deflection: enters SQUEEZE. */
    ring_input_update(&ring, 1248U); /* delta -800 -> bend -390 */
    assert(ring.bend == -390);
    assert(ring.state == RING_STATE_SQUEEZE);
    assert(ring.state_changed);

    /* Same reading again: state_changed clears. */
    ring_input_update(&ring, 1248U);
    assert(ring.state == RING_STATE_SQUEEZE);
    assert(!ring.state_changed);

    /* Hysteresis: -244 is below ENTER but still held while inside SQUEEZE. */
    ring_input_update(&ring, 1548U); /* delta -500 -> bend -244 */
    assert(ring.bend == -244);
    assert(ring.state == RING_STATE_SQUEEZE);
    assert(!ring.state_changed);

    /* Small deflection above release threshold returns to NEUTRAL. */
    ring_input_update(&ring, 1848U); /* bend -97 > -120 */
    assert(ring.state == RING_STATE_NEUTRAL);
    assert(ring.state_changed);
}

static void test_pull_enter_and_hysteresis(void) {
    RingInput ring;
    ring_input_init(&ring, 2048U);

    ring_input_update(&ring, 2548U); /* delta +500 -> bend 244 */
    assert(ring.bend == 244);
    assert(ring.state == RING_STATE_NEUTRAL);

    ring_input_update(&ring, 2848U); /* delta +800 -> bend 390 */
    assert(ring.bend == 390);
    assert(ring.state == RING_STATE_PULL);
    assert(ring.state_changed);

    ring_input_update(&ring, 2548U); /* bend 244 >= 120: still PULL */
    assert(ring.state == RING_STATE_PULL);
    assert(!ring.state_changed);

    ring_input_update(&ring, 2248U); /* delta +200 -> bend 97 < 120 */
    assert(ring.state == RING_STATE_NEUTRAL);
    assert(ring.state_changed);
}

static void test_direct_squeeze_to_pull(void) {
    RingInput ring;
    ring_input_init(&ring, 2048U);

    ring_input_update(&ring, 1248U);
    assert(ring.state == RING_STATE_SQUEEZE);

    ring_input_update(&ring, 2848U);
    assert(ring.state == RING_STATE_PULL);
    assert(ring.state_changed);
}

static void test_clamp_to_bend_range(void) {
    RingInput low;
    ring_input_init(&low, 0U);
    ring_input_update(&low, 4095U);
    assert(low.bend == RING_BEND_MAX);
    assert(low.state == RING_STATE_PULL);

    RingInput high;
    ring_input_init(&high, 4000U);
    ring_input_update(&high, 0U);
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
    test_squeeze_enter_and_hysteresis();
    test_pull_enter_and_hysteresis();
    test_direct_squeeze_to_pull();
    test_clamp_to_bend_range();
    test_state_names();
    printf("RingConController host tests PASSED!\n");
    return 0;
}
