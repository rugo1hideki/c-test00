#include "ring_input.h"

void ring_input_init(RingInput *input, uint16_t center_raw) {
    input->center_raw    = center_raw;
    input->bend          = 0;
    input->state         = RING_STATE_NEUTRAL;
    input->state_changed = false;
}

void ring_input_update(RingInput *input, uint16_t raw) {
    int32_t delta = (int32_t)raw - (int32_t)input->center_raw;
    int32_t bend  = (delta * (int32_t)RING_BEND_MAX) / RING_ADC_FULL_SCALE;

    if (bend < RING_BEND_MIN) {
        bend = RING_BEND_MIN;
    } else if (bend > RING_BEND_MAX) {
        bend = RING_BEND_MAX;
    }
    input->bend = (int16_t)bend;

    RingState previous = input->state;

    switch (input->state) {
        case RING_STATE_NEUTRAL:
            if (bend <= -RING_ENTER_THRESHOLD) {
                input->state = RING_STATE_SQUEEZE;
            } else if (bend >= RING_ENTER_THRESHOLD) {
                input->state = RING_STATE_PULL;
            }
            break;

        case RING_STATE_SQUEEZE:
            if (bend >= RING_ENTER_THRESHOLD) {
                input->state = RING_STATE_PULL;
            } else if (bend > -RING_RELEASE_THRESHOLD) {
                input->state = RING_STATE_NEUTRAL;
            }
            break;

        case RING_STATE_PULL:
            if (bend <= -RING_ENTER_THRESHOLD) {
                input->state = RING_STATE_SQUEEZE;
            } else if (bend < RING_RELEASE_THRESHOLD) {
                input->state = RING_STATE_NEUTRAL;
            }
            break;

        default:
            input->state = RING_STATE_NEUTRAL;
            break;
    }

    input->state_changed = (input->state != previous);
}

const char *ring_state_name(RingState state) {
    switch (state) {
        case RING_STATE_NEUTRAL: return "NEUTRAL";
        case RING_STATE_SQUEEZE: return "SQUEEZE";
        case RING_STATE_PULL:    return "PULL";
        default:                 return "UNKNOWN";
    }
}
