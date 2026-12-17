#ifndef RING_REP_H
#define RING_REP_H

#include <stdbool.h>
#include <stdint.h>

#include "ring_input.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RING_EVENT_NONE = 0,
    RING_EVENT_SQUEEZE_START,
    RING_EVENT_SQUEEZE_END
} RingEvent;

typedef struct {
    bool squeeze_active;
    uint32_t squeeze_start_ms;
    uint32_t squeeze_hold_ms;
    uint32_t completed_reps;
} RingRepCounter;

void ring_rep_init(RingRepCounter *counter);

/**
 * @brief Track squeeze start/end and count completed repetitions.
 *
 * Call once per sample with the current RingState and millisecond timestamp.
 * Returns SQUEEZE_START on entering SQUEEZE, SQUEEZE_END when leaving it
 * (which increments completed_reps), otherwise NONE.
 */
RingEvent ring_rep_update(RingRepCounter *counter, RingState state, uint32_t now_ms);

const char *ring_event_name(RingEvent event);

#ifdef __cplusplus
}
#endif

#endif /* RING_REP_H */
