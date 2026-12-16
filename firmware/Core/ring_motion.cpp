#include "ring_motion.hpp"

namespace {

constexpr std::int32_t abs32(std::int32_t value) noexcept {
    return (value < 0) ? -value : value;
}

} // namespace

namespace ring {

bool motion_update(Motion& motion, const Mpu6050Sample& sample, std::uint32_t now_ms) noexcept {
    /* Lean angle without atan(): ax / (|ax| + |az|) stays in -1000..+1000 and
     * is 0 when the ring stands upright (gravity on Z). */
    const std::int32_t ax = sample.accel_x;
    const std::int32_t az = sample.accel_z;
    const std::int32_t span = abs32(ax) + abs32(az);

    std::int32_t tilt_now = 0;
    if (span > kTiltMinSpan) {
        tilt_now = (ax * 1000) / span;
    }

    /* Light smoothing: 25% of the new value per sample. */
    motion.tilt = ((motion.tilt * 3) + tilt_now) / 4;

    /* Motion strength = magnitude of the rotation vector. */
    const std::int32_t swing_now =
        abs32(sample.gyro_x) + abs32(sample.gyro_y) + abs32(sample.gyro_z);
    motion.swing = ((motion.swing * 3) + swing_now) / 4;

    /* Strike: a strong movement counts once, then the ring has to calm down
     * below the release threshold, and the cooldown has to pass. */
    bool strike = false;

    if (!motion.shake) {
        if (swing_now >= kStrikeRaw) {
            motion.shake = true;

            const bool cooling = (motion.strikes > 0U) &&
                                 ((now_ms - motion.last_strike_ms) < kCooldownMs);
            if (!cooling) {
                ++motion.strikes;
                motion.last_strike_ms = now_ms;
                strike = true;
            }
        }
    } else if (swing_now <= kReleaseRaw) {
        motion.shake = false;
    }

    return strike;
}

std::uint32_t motion_swing_dps(const Motion& motion) noexcept {
    if (motion.swing <= 0) {
        return 0U;
    }
    return static_cast<std::uint32_t>(motion.swing / MPU6050_GYRO_LSB_PER_DPS);
}

} // namespace ring

/* C ABI for the C parts of the firmware (main.c):
 * keeps calling code simple while the logic stays in C++ with tests. */
extern "C" {

void ring_motion_init(RingMotion* motion) {
    if (motion != nullptr) {
        *motion = ring::Motion{};
    }
}

bool ring_motion_update(RingMotion* motion, const Mpu6050Sample* sample, uint32_t now_ms) {
    if ((motion == nullptr) || (sample == nullptr)) {
        return false;
    }
    return ring::motion_update(*motion, *sample, now_ms);
}

uint32_t ring_motion_swing_dps(const RingMotion* motion) {
    if (motion == nullptr) {
        return 0U;
    }
    return ring::motion_swing_dps(*motion);
}

} // extern "C"
