#ifndef RING_INPUT_HPP
#define RING_INPUT_HPP

#include <cstdint>

#include "ring_input.h"

namespace ring {

using Input = RingInput;
using State = RingState;

inline constexpr std::uint32_t kFilterWindow = RING_FILTER_WINDOW;
inline constexpr std::int32_t kAdcFullScale = RING_ADC_FULL_SCALE;
inline constexpr std::int32_t kBendMin = RING_BEND_MIN;
inline constexpr std::int32_t kBendMax = RING_BEND_MAX;
inline constexpr std::int32_t kEnterThreshold = RING_ENTER_THRESHOLD;
inline constexpr std::int32_t kReleaseThreshold = RING_RELEASE_THRESHOLD;

void input_init(Input& input, std::uint16_t center_raw) noexcept;

/**
 * Filter a raw 12-bit ADC reading, convert it into bend and update the state.
 * Left/negative deflection = SQUEEZE, right/positive deflection = PULL.
 */
void input_update(Input& input, std::uint16_t raw) noexcept;

[[nodiscard]] const char* state_name(State state) noexcept;

}  // namespace ring

#endif /* RING_INPUT_HPP */
