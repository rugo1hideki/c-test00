#ifndef RING_MOTION_HPP
#define RING_MOTION_HPP

#include <cstdint>

#include "ring_motion.h"

namespace ring {

/** Below this the accelerometer reading is too noisy to mean anything (~0.02 g). */
inline constexpr std::int32_t kTiltMinSpan = 400;

/* Motion thresholds in raw gyro LSB (131 LSB = 1 deg/s), shared with the C API. */
inline constexpr std::int32_t kStrikeRaw = RING_MOTION_STRIKE_RAW;
inline constexpr std::int32_t kReleaseRaw = RING_MOTION_RELEASE_RAW;
inline constexpr std::uint32_t kCooldownMs = RING_MOTION_COOLDOWN_MS;

/** RingMotion from ring_motion.h, used through references in C++ code. */
using Motion = RingMotion;

/**
 * Turn raw sensor samples into lean, motion strength and strikes.
 * @return true on the sample where a new strike is detected.
 * Call once per sample (every 20 ms) so timing stays accurate.
 */
[[nodiscard]] bool motion_update(Motion& motion, const Mpu6050Sample& sample,
                                 std::uint32_t now_ms) noexcept;

/** Current motion strength in deg/s (sum of the three axes). */
[[nodiscard]] std::uint32_t motion_swing_dps(const Motion& motion) noexcept;

}  // namespace ring

#endif /* RING_MOTION_HPP */
