#include "ring_rep.h"

#include <assert.h>
#include <stdio.h>

static void test_squeeze_start_end_and_rep_count(void) {
    RingRepCounter reps;
    ring_rep_init(&reps);

    assert(ring_rep_update(&reps, RING_STATE_NEUTRAL, 0U) == RING_EVENT_NONE);
    assert(reps.completed_reps == 0U);
    assert(!reps.squeeze_active);

    assert(ring_rep_update(&reps, RING_STATE_SQUEEZE, 100U) == RING_EVENT_SQUEEZE_START);
    assert(reps.squeeze_active);
    assert(reps.completed_reps == 0U);

    assert(ring_rep_update(&reps, RING_STATE_SQUEEZE, 200U) == RING_EVENT_NONE);
    assert(reps.completed_reps == 0U);

    assert(ring_rep_update(&reps, RING_STATE_NEUTRAL, 300U) == RING_EVENT_SQUEEZE_END);
    assert(!reps.squeeze_active);
    assert(reps.completed_reps == 1U);
    assert(reps.squeeze_hold_ms == 200U);
}

static void test_two_reps_and_pull_does_not_count(void) {
    RingRepCounter reps;
    ring_rep_init(&reps);

    assert(ring_rep_update(&reps, RING_STATE_PULL, 10U) == RING_EVENT_NONE);
    assert(ring_rep_update(&reps, RING_STATE_NEUTRAL, 20U) == RING_EVENT_NONE);
    assert(reps.completed_reps == 0U);

    assert(ring_rep_update(&reps, RING_STATE_SQUEEZE, 500U) == RING_EVENT_SQUEEZE_START);
    assert(ring_rep_update(&reps, RING_STATE_PULL, 650U) == RING_EVENT_SQUEEZE_END);
    assert(reps.completed_reps == 1U);
    assert(reps.squeeze_hold_ms == 150U);

    assert(ring_rep_update(&reps, RING_STATE_SQUEEZE, 800U) == RING_EVENT_SQUEEZE_START);
    assert(ring_rep_update(&reps, RING_STATE_NEUTRAL, 900U) == RING_EVENT_SQUEEZE_END);
    assert(reps.completed_reps == 2U);
    assert(reps.squeeze_hold_ms == 100U);
}

static void test_time_wrap_around(void) {
    RingRepCounter reps;
    ring_rep_init(&reps);

    assert(ring_rep_update(&reps, RING_STATE_SQUEEZE, 0xFFFFFFF0UL) ==
           RING_EVENT_SQUEEZE_START);
    assert(ring_rep_update(&reps, RING_STATE_NEUTRAL, 0x00000010UL) ==
           RING_EVENT_SQUEEZE_END);
    assert(reps.completed_reps == 1U);
    assert(reps.squeeze_hold_ms == 0x20UL); /* 32 ms across wrap */
}

static void test_event_names(void) {
    assert(ring_event_name(RING_EVENT_SQUEEZE_START)[0] == 'S');
    assert(ring_event_name(RING_EVENT_SQUEEZE_END)[0] == 'S');
    assert(ring_event_name(RING_EVENT_NONE)[0] == 'N');
}

int main(void) {
    test_squeeze_start_end_and_rep_count();
    test_two_reps_and_pull_does_not_count();
    test_time_wrap_around();
    test_event_names();
    printf("RingConController ring_rep tests PASSED!\n");
    return 0;
}
