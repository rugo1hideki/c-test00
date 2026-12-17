#ifndef RING_REP_HPP
#define RING_REP_HPP

#include <cstdint>

#include "ring_rep.h"

namespace ring {

using RepCounter = RingRepCounter;
using Event = RingEvent;
using State = RingState;

void rep_init(RepCounter& counter) noexcept;

/**
 * Track squeeze start/end and count completed repetitions.
 * Call once per sample with the current state and millisecond timestamp.
 */
[[nodiscard]] Event rep_update(RepCounter& counter, State state,
                               std::uint32_t now_ms) noexcept;

[[nodiscard]] const char* event_name(Event event) noexcept;

} // namespace ring

#endif /* RING_REP_HPP */
