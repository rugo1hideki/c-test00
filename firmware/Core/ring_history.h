#ifndef RING_HISTORY_H
#define RING_HISTORY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Firmware-facing API for the 500 ms sample history (25 samples at 20 ms).
 * The window itself is a ring::RingQueue stored in static RAM inside
 * ring_history.cpp, so main.c does not need to know the C++ layout.
 * Single-threaded: call only from the main loop (not from an ISR).
 */
void ring_history_reset(void);

/** Add one sample; when the window is full the oldest sample is dropped. */
void ring_history_add(int16_t bend, uint16_t swing_dps);

uint32_t ring_history_count(void);
int32_t ring_history_avg_bend(void);
uint32_t ring_history_peak_swing(void);

#ifdef __cplusplus
}
#endif

#endif /* RING_HISTORY_H */
