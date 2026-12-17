#include "ring_history.hpp"

#include "ring_history.h"

namespace ring {

void history_push(History& history, const HistorySample& sample) noexcept {
    if (history.full()) {
        (void)history.pop(); /* drop the oldest sample to make room */
    }
    (void)history.push(sample);
}

void history_clear(History& history) noexcept {
    history.clear();
}

std::size_t history_size(const History& history) noexcept {
    return history.size();
}

std::int32_t history_average_bend(const History& history) noexcept {
    if (history.empty()) {
        return 0;
    }
    std::int32_t sum = 0;
    const std::size_t count = history.size();
    for (std::size_t i = 0U; i < count; ++i) {
        sum += static_cast<std::int32_t>(history[i].bend);
    }
    return sum / static_cast<std::int32_t>(count);
}

std::uint32_t history_peak_swing(const History& history) noexcept {
    std::uint32_t peak = 0U;
    const std::size_t count = history.size();
    for (std::size_t i = 0U; i < count; ++i) {
        if (static_cast<std::uint32_t>(history[i].swing_dps) > peak) {
            peak = static_cast<std::uint32_t>(history[i].swing_dps);
        }
    }
    return peak;
}

}  // namespace ring

namespace {

/* The firmware has a single control loop, so one static window is enough.
   It lives in .bss (no heap, no dynamic initialization). */
ring::History g_history;

}  // namespace

/* C ABI for main.c: same C++ core, thin wrappers. */
extern "C" {

void ring_history_reset(void) {
    ring::history_clear(g_history);
}

void ring_history_add(int16_t bend, uint16_t swing_dps) {
    ring::history_push(g_history, ring::HistorySample{bend, swing_dps});
}

uint32_t ring_history_count(void) {
    return static_cast<uint32_t>(ring::history_size(g_history));
}

int32_t ring_history_avg_bend(void) {
    return ring::history_average_bend(g_history);
}

uint32_t ring_history_peak_swing(void) {
    return ring::history_peak_swing(g_history);
}

}  // extern "C"
