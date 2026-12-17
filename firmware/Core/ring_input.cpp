#include "ring_input.hpp"

namespace ring {

void input_init(Input& input, std::uint16_t center_raw) noexcept {
    input.center_raw = center_raw;
    for (auto& sample : input.filter_samples) {
        sample = center_raw;
    }
    input.filter_sum = static_cast<std::uint32_t>(center_raw) * RING_FILTER_WINDOW;
    input.filter_index = 0U;
    input.filtered_raw = center_raw;
    input.bend = 0;
    input.state = RING_STATE_NEUTRAL;
    input.state_changed = false;
}

void input_update(Input& input, std::uint16_t raw) noexcept {
    /* Moving-average filter over the last RING_FILTER_WINDOW raw samples. */
    input.filter_sum -= input.filter_samples[input.filter_index];
    input.filter_samples[input.filter_index] = raw;
    input.filter_sum += raw;
    ++input.filter_index;
    if (input.filter_index >= RING_FILTER_WINDOW) {
        input.filter_index = 0U;
    }

    input.filtered_raw =
        static_cast<std::uint16_t>(input.filter_sum / RING_FILTER_WINDOW);

    const std::int32_t delta = static_cast<std::int32_t>(input.filtered_raw) -
                               static_cast<std::int32_t>(input.center_raw);
    std::int32_t bend = (delta * static_cast<std::int32_t>(RING_BEND_MAX)) /
                        static_cast<std::int32_t>(RING_ADC_FULL_SCALE);

    if (bend < RING_BEND_MIN) {
        bend = RING_BEND_MIN;
    } else if (bend > RING_BEND_MAX) {
        bend = RING_BEND_MAX;
    }
    input.bend = static_cast<std::int16_t>(bend);

    const State previous = input.state;

    switch (input.state) {
        case RING_STATE_NEUTRAL:
            if (bend <= -RING_ENTER_THRESHOLD) {
                input.state = RING_STATE_SQUEEZE;
            } else if (bend >= RING_ENTER_THRESHOLD) {
                input.state = RING_STATE_PULL;
            }
            break;

        case RING_STATE_SQUEEZE:
            if (bend >= RING_ENTER_THRESHOLD) {
                input.state = RING_STATE_PULL;
            } else if (bend > -RING_RELEASE_THRESHOLD) {
                input.state = RING_STATE_NEUTRAL;
            }
            break;

        case RING_STATE_PULL:
            if (bend <= -RING_ENTER_THRESHOLD) {
                input.state = RING_STATE_SQUEEZE;
            } else if (bend < RING_RELEASE_THRESHOLD) {
                input.state = RING_STATE_NEUTRAL;
            }
            break;

        default:
            input.state = RING_STATE_NEUTRAL;
            break;
    }

    input.state_changed = (input.state != previous);
}

const char* state_name(State state) noexcept {
    switch (state) {
        case RING_STATE_NEUTRAL: return "NEUTRAL";
        case RING_STATE_SQUEEZE: return "SQUEEZE";
        case RING_STATE_PULL:    return "PULL";
        default:                 return "UNKNOWN";
    }
}

} // namespace ring

/* C ABI for main.c and the rest of the C firmware. */
extern "C" {

void ring_input_init(RingInput* input, uint16_t center_raw) {
    if (input != nullptr) {
        ring::input_init(*input, center_raw);
    }
}

void ring_input_update(RingInput* input, uint16_t raw) {
    if (input != nullptr) {
        ring::input_update(*input, raw);
    }
}

const char* ring_state_name(RingState state) {
    return ring::state_name(state);
}

} // extern "C"
