#ifndef RING_INPUT_H
#define RING_INPUT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Number of raw ADC samples averaged by the moving-average filter (power of 2). */
#define RING_FILTER_WINDOW     8U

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
    uint16_t filter_samples[RING_FILTER_WINDOW];
    uint32_t filter_sum;
    uint32_t filter_index;
    uint16_t filtered_raw; /* moving-average filtered ADC value */
    int16_t bend;          /* signed bend in [-1000, +1000] */
    RingState state;
    bool state_changed;    /* true only on the update that changed state */
} RingInput;

void ring_input_init(RingInput *input, uint16_t center_raw);

/**
 * @brief Filter a raw 12-bit ADC reading, convert into bend and update state.
 *
 * The raw value goes through a moving average first. Left/negative deflection
 * (ADC below center) = SQUEEZE, right/positive deflection = PULL.
 * Hysteresis prevents rapid toggling around a threshold.
 */
void ring_input_update(RingInput *input, uint16_t raw);

const char *ring_state_name(RingState state);

#ifdef __cplusplus
}
#endif

#endif /* RING_INPUT_H */
