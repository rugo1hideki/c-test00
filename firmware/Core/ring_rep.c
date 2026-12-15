#include "ring_rep.h"

void ring_rep_init(RingRepCounter *counter) {
    counter->squeeze_active   = false;
    counter->squeeze_start_ms = 0U;
    counter->squeeze_hold_ms  = 0U;
    counter->completed_reps   = 0U;
}

RingEvent ring_rep_update(RingRepCounter *counter, RingState state, uint32_t now_ms) {
    bool squeezing = (state == RING_STATE_SQUEEZE);
    RingEvent event = RING_EVENT_NONE;

    if (squeezing && !counter->squeeze_active) {
        counter->squeeze_active   = true;
        counter->squeeze_start_ms = now_ms;
        event = RING_EVENT_SQUEEZE_START;
    } else if (!squeezing && counter->squeeze_active) {
        counter->squeeze_active  = false;
        counter->squeeze_hold_ms = now_ms - counter->squeeze_start_ms;
        counter->completed_reps++;
        event = RING_EVENT_SQUEEZE_END;
    }

    return event;
}

const char *ring_event_name(RingEvent event) {
    switch (event) {
        case RING_EVENT_SQUEEZE_START: return "SQUEEZE_START";
        case RING_EVENT_SQUEEZE_END:   return "SQUEEZE_END";
        default:                       return "NONE";
    }
}
