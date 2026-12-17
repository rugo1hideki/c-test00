#include "ring_rep.hpp"

namespace ring {

void rep_init(RepCounter& counter) noexcept {
    counter = RepCounter{};
}

Event rep_update(RepCounter& counter, State state, std::uint32_t now_ms) noexcept {
    const bool squeezing = (state == RING_STATE_SQUEEZE);
    Event event = RING_EVENT_NONE;

    if (squeezing && !counter.squeeze_active) {
        counter.squeeze_active = true;
        counter.squeeze_start_ms = now_ms;
        event = RING_EVENT_SQUEEZE_START;
    } else if (!squeezing && counter.squeeze_active) {
        counter.squeeze_active = false;
        counter.squeeze_hold_ms = now_ms - counter.squeeze_start_ms;
        ++counter.completed_reps;
        event = RING_EVENT_SQUEEZE_END;
    }

    return event;
}

const char* event_name(Event event) noexcept {
    switch (event) {
        case RING_EVENT_SQUEEZE_START: return "SQUEEZE_START";
        case RING_EVENT_SQUEEZE_END:   return "SQUEEZE_END";
        default:                       return "NONE";
    }
}

} // namespace ring

/* C ABI for main.c and the rest of the C firmware. */
extern "C" {

void ring_rep_init(RingRepCounter* counter) {
    if (counter != nullptr) {
        ring::rep_init(*counter);
    }
}

RingEvent ring_rep_update(RingRepCounter* counter, RingState state, uint32_t now_ms) {
    if (counter == nullptr) {
        return RING_EVENT_NONE;
    }
    return ring::rep_update(*counter, state, now_ms);
}

const char* ring_event_name(RingEvent event) {
    return ring::event_name(event);
}

} // extern "C"
