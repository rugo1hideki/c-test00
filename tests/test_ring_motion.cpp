#include <gtest/gtest.h>

#include <cstdint>

#include "ring_motion.hpp"

namespace {

using ring::Motion;

constexpr std::int16_t kAccel1g = static_cast<std::int16_t>(MPU6050_ACCEL_LSB_PER_G);

Mpu6050Sample make_sample(std::int16_t ax, std::int16_t ay, std::int16_t az,
                          std::int16_t gx, std::int16_t gy, std::int16_t gz) noexcept {
    Mpu6050Sample sample{};
    sample.accel_x = ax;
    sample.accel_y = ay;
    sample.accel_z = az;
    sample.gyro_x = gx;
    sample.gyro_y = gy;
    sample.gyro_z = gz;
    sample.temperature_c10 = 245;
    return sample;
}

Mpu6050Sample still_sample() noexcept {
    /* Ring standing upright: gravity on Z only, no rotation. */
    return make_sample(0, 0, kAccel1g, 0, 0, 0);
}

std::int16_t dps_to_raw(int dps) noexcept {
    return static_cast<std::int16_t>(dps * MPU6050_GYRO_LSB_PER_DPS);
}

std::int32_t abs32(std::int32_t value) noexcept {
    return (value < 0) ? -value : value;
}

TEST(RingMotion, DefaultStateIsZero) {
    const Motion motion{};
    EXPECT_EQ(motion.tilt, 0);
    EXPECT_EQ(motion.swing, 0);
    EXPECT_FALSE(motion.shake);
    EXPECT_EQ(motion.strikes, 0U);
    EXPECT_EQ(ring::motion_swing_dps(motion), 0U);
}

TEST(RingMotion, ConstantsMatchHardwareRanges) {
    static_assert(ring::kStrikeRaw == 150 * MPU6050_GYRO_LSB_PER_DPS);
    static_assert(ring::kReleaseRaw == 60 * MPU6050_GYRO_LSB_PER_DPS);
    static_assert(ring::kCooldownMs == 350U);
    SUCCEED();
}

TEST(RingMotion, StillRingStaysQuiet) {
    Motion motion{};
    const Mpu6050Sample still = still_sample();

    for (std::uint32_t i = 0U; i < 20U; ++i) {
        EXPECT_FALSE(ring::motion_update(motion, still, i * 20U));
    }

    EXPECT_EQ(motion.tilt, 0);
    EXPECT_EQ(motion.swing, 0);
    EXPECT_EQ(motion.strikes, 0U);
    EXPECT_FALSE(motion.shake);
    EXPECT_EQ(ring::motion_swing_dps(motion), 0U);
}

TEST(RingMotion, TiltFollowsAccelX) {
    Motion motion{};

    /* 45 degrees: ax == az -> about +500 (the 3/4 smoothing settles ~3 below). */
    const Mpu6050Sample lean_right = make_sample(8192, 0, 8192, 0, 0, 0);
    for (std::uint32_t i = 0U; i < 40U; ++i) {
        EXPECT_FALSE(ring::motion_update(motion, lean_right, i * 20U));
    }
    EXPECT_LE(abs32(motion.tilt - 500), 5);

    /* Mirror image: about -500. */
    const Mpu6050Sample lean_left = make_sample(-8192, 0, 8192, 0, 0, 0);
    for (std::uint32_t i = 0U; i < 40U; ++i) {
        EXPECT_FALSE(ring::motion_update(motion, lean_left, 1000U + i * 20U));
    }
    EXPECT_LE(abs32(motion.tilt + 500), 5);
}

TEST(RingMotion, TiltIgnoresNoise) {
    Motion motion{};

    /* Tiny readings are treated as noise: the lean must stay at zero. */
    const Mpu6050Sample noise = make_sample(150, 0, 150, 0, 0, 0);
    for (std::uint32_t i = 0U; i < 40U; ++i) {
        (void)ring::motion_update(motion, noise, i * 20U);
    }
    EXPECT_EQ(motion.tilt, 0);
}

TEST(RingMotion, TiltFullScaleIsBounded) {
    Motion motion{};

    /* All gravity on X: the value must stay inside -1000..+1000. */
    const Mpu6050Sample on_side = make_sample(kAccel1g, 0, 0, 0, 0, 0);
    for (std::uint32_t i = 0U; i < 40U; ++i) {
        (void)ring::motion_update(motion, on_side, i * 20U);
    }
    EXPECT_LE(motion.tilt, 1000);
    EXPECT_GE(motion.tilt, 990);  /* ax / (|ax| + 0) = 1.0 -> 1000 */
}

TEST(RingMotion, StrikeDetectionAndCooldown) {
    Motion motion{};
    const Mpu6050Sample still = still_sample();
    /* 200 deg/s on two axes: 400 deg/s total, well above the 150 threshold. */
    const Mpu6050Sample hit = make_sample(0, 0, kAccel1g,
                                          dps_to_raw(200), dps_to_raw(200), 0);

    EXPECT_FALSE(ring::motion_update(motion, still, 0U));

    /* First strong movement -> one strike. */
    EXPECT_TRUE(ring::motion_update(motion, hit, 20U));
    EXPECT_EQ(motion.strikes, 1U);
    EXPECT_TRUE(motion.shake);

    /* Still moving -> the same strike must not count twice. */
    EXPECT_FALSE(ring::motion_update(motion, hit, 40U));
    EXPECT_EQ(motion.strikes, 1U);

    /* Calm down below the release threshold -> shake ends, no new strike. */
    EXPECT_FALSE(ring::motion_update(motion, still, 60U));
    EXPECT_FALSE(motion.shake);

    /* New movement inside the 350 ms cooldown -> no strike. */
    EXPECT_FALSE(ring::motion_update(motion, hit, 80U));
    EXPECT_EQ(motion.strikes, 1U);
    EXPECT_TRUE(motion.shake);

    (void)ring::motion_update(motion, still, 100U);
    EXPECT_FALSE(motion.shake);

    /* After the cooldown -> the next strike counts. */
    EXPECT_TRUE(ring::motion_update(motion, hit, 500U));
    EXPECT_EQ(motion.strikes, 2U);
}

TEST(RingMotion, StrikeThresholdBoundary) {
    /* Just below the threshold: no strike. */
    Motion motion{};
    const Mpu6050Sample below = make_sample(
        0, 0, kAccel1g, static_cast<std::int16_t>(ring::kStrikeRaw - 1), 0, 0);
    EXPECT_FALSE(ring::motion_update(motion, below, 0U));
    EXPECT_EQ(motion.strikes, 0U);

    /* Exactly at the threshold: strike. */
    motion = Motion{};
    const Mpu6050Sample at = make_sample(
        0, 0, kAccel1g, static_cast<std::int16_t>(ring::kStrikeRaw), 0, 0);
    EXPECT_TRUE(ring::motion_update(motion, at, 0U));
    EXPECT_EQ(motion.strikes, 1U);
}

TEST(RingMotion, ReleaseHysteresis) {
    Motion motion{};
    const Mpu6050Sample hit = make_sample(0, 0, kAccel1g, dps_to_raw(200), 0, 0);
    /* Between release (60) and strike (150) deg/s. */
    const Mpu6050Sample middle = make_sample(0, 0, kAccel1g, dps_to_raw(100), 0, 0);

    EXPECT_TRUE(ring::motion_update(motion, hit, 0U));
    EXPECT_TRUE(motion.shake);

    /* Medium movement is not enough to end a shake... */
    EXPECT_FALSE(ring::motion_update(motion, middle, 20U));
    EXPECT_TRUE(motion.shake);

    /* ...but it also does not produce a new strike. */
    EXPECT_EQ(motion.strikes, 1U);
}

TEST(RingMotion, SwingStrengthIsSmoothedInDegreesPerSecond) {
    Motion motion{};
    const Mpu6050Sample moving = make_sample(
        0, 0, kAccel1g, dps_to_raw(200), dps_to_raw(200), 0);

    for (std::uint32_t i = 0U; i < 40U; ++i) {
        (void)ring::motion_update(motion, moving, i * 20U);
    }
    EXPECT_LE(abs32(static_cast<std::int32_t>(ring::motion_swing_dps(motion)) - 400), 2);
}

TEST(RingMotion, CApiRejectsNullPointers) {
    RingMotion motion;
    ring_motion_init(&motion);
    const Mpu6050Sample still = still_sample();

    EXPECT_FALSE(ring_motion_update(nullptr, &still, 0U));
    EXPECT_FALSE(ring_motion_update(&motion, nullptr, 0U));
    EXPECT_EQ(ring_motion_swing_dps(nullptr), 0U);
}

TEST(RingMotion, CApiForwardsToCppImplementation) {
    RingMotion motion;
    ring_motion_init(&motion);
    const Mpu6050Sample hit = make_sample(0, 0, kAccel1g, dps_to_raw(200), 0, 0);

    EXPECT_TRUE(ring_motion_update(&motion, &hit, 0U));
    EXPECT_EQ(motion.strikes, 1U);
    EXPECT_EQ(ring_motion_swing_dps(&motion), 50U);  /* 200 / 4 on the first sample */
}

} // namespace
