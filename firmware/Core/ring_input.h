#ifndef RING_INPUT_H
#define RING_INPUT_H

#include <stdbool.h>
#include <stdint.h>

/* Full-scale ADC deflection from the calibrated neutral point. */
#define RING_ADC_FULL_SCALE    2048
#define RING_BEND_MIN          (-1000)
#define RING_BEND_MAX          1000

/* Enter a state when |bend| reaches ENTER; return to neutral below RELEASE. */
#define RING_ENTER_THRESHOLD   300
#define RING_RELEASE_THRESHOLD 120

typedef enum {
    RING_STATE_NEUTRAL = 0,
    RING_STATE_SQUEEZE,
    RING_STATE_PULL
} RingState;

typedef struct {
    uint16_t center_raw;   /* calibrated neutral ADC reading */
    int16_t bend;          /* signed bend in [-1000, +1000] */
    RingState state;
    bool state_changed;    /* true only on the update that changed state */
} RingInput;

void ring_input_init(RingInput *input, uint16_t center_raw);

/**
 * @brief Convert a raw 12-bit ADC reading into bend and update the state.
 *
 * Left/negative deflection (ADC below center) = SQUEEZE.
 * Right/positive deflection (ADC above center) = PULL.
 * Uses hysteresis so noise around a threshold does not cause rapid toggling.
 */
void ring_input_update(RingInput *input, uint16_t raw);

const char *ring_state_name(RingState state);

#endif /* RING_INPUT_H */
