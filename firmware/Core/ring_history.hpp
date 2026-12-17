#ifndef RING_HISTORY_HPP
#define RING_HISTORY_HPP

#include <cstddef>
#include <cstdint>

#include "ring_queue.hpp"

namespace ring {

/** One control-loop sample kept in the short-term history. */
struct HistorySample {
    std::int16_t bend = 0;        /* filtered bend, -1000..+1000 */
    std::uint16_t swing_dps = 0;  /* smoothed swing strength, deg/s */
};

/** 25 samples x 20 ms = 500 ms sliding window (same period as the OLED refresh). */
inline constexpr std::size_t kHistoryCapacity = 25U;

using History = RingQueue<HistorySample, kHistoryCapacity>;

/** Append a sample; when the window is full the oldest sample is dropped. */
void history_push(History& history, const HistorySample& sample) noexcept;

void history_clear(History& history) noexcept;

[[nodiscard]] std::size_t history_size(const History& history) noexcept;

/** Mean bend over the window (integer division), 0 when the history is empty. */
[[nodiscard]] std::int32_t history_average_bend(const History& history) noexcept;

/** Largest swing in deg/s over the window, 0 when the history is empty. */
[[nodiscard]] std::uint32_t history_peak_swing(const History& history) noexcept;

} // namespace ring

#endif /* RING_HISTORY_HPP */
