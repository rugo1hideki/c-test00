#include "ring_motion.h"

#include <assert.h>
#include <stdio.h>

/* 1 g on the accelerometer and the default full-scale ranges. */
#define ACCEL_1G MPU6050_ACCEL_LSB_PER_G

static Mpu6050Sample make(int16_t ax, int16_t ay, int16_t az,
                          int16_t gx, int16_t gy, int16_t gz) {
    Mpu6050Sample s;
    s.accel_x = ax;
    s.accel_y = ay;
    s.accel_z = az;
    s.gyro_x = gx;
    s.gyro_y = gy;
    s.gyro_z = gz;
    s.temperature_c10 = 245;
    return s;
}

static Mpu6050Sample still_sample(void) {
    /* Ring standing upright: gravity on Z only, no rotation. */
    return make(0, 0, (int16_t)ACCEL_1G, 0, 0, 0);
}

static int32_t abs32(int32_t v) {
    return (v < 0) ? -v : v;
}

static void test_still_ring(void) {
    RingMotion motion;
    ring_motion_init(&motion);

    Mpu6050Sample s = still_sample();
    for (uint32_t i = 0U; i < 20U; i++) {
        assert(!ring_motion_update(&motion, &s, i * 20U));
    }

    assert(motion.tilt == 0);
    assert(motion.swing == 0);
    assert(motion.strikes == 0U);
    assert(!motion.shake);
    assert(ring_motion_swing_dps(&motion) == 0U);
}

static void test_tilt_follows_accel_x(void) {
    RingMotion motion;
    ring_motion_init(&motion);

    /* 45 degrees: ax == az -> about +500 (the 3/4 smoothing settles ~3 below). */
    Mpu6050Sample lean_right = make(8192, 0, 8192, 0, 0, 0);
    for (uint32_t i = 0U; i < 40U; i++) {
        (void)ring_motion_update(&motion, &lean_right, i * 20U);
    }
    assert(abs32(motion.tilt - 500) <= 5);

    /* Mirror image: about -500. */
    Mpu6050Sample lean_left = make(-8192, 0, 8192, 0, 0, 0);
    for (uint32_t i = 0U; i < 40U; i++) {
        (void)ring_motion_update(&motion, &lean_left, 1000U + i * 20U);
    }
    assert(abs32(motion.tilt + 500) <= 5);
}

static void test_tilt_ignores_noise(void) {
    RingMotion motion;
    ring_motion_init(&motion);

    /* Tiny readings are treated as noise: the lean must stay at zero. */
    Mpu6050Sample noise = make(150, 0, 150, 0, 0, 0);
    for (uint32_t i = 0U; i < 40U; i++) {
        (void)ring_motion_update(&motion, &noise, i * 20U);
    }
    assert(motion.tilt == 0);
}

static void test_tilt_full_scale_is_bounded(void) {
    RingMotion motion;
    ring_motion_init(&motion);

    /* All gravity on X: the value must stay inside -1000..+1000. */
    Mpu6050Sample on_side = make((int16_t)ACCEL_1G, 0, 0, 0, 0, 0);
    for (uint32_t i = 0U; i < 40U; i++) {
        (void)ring_motion_update(&motion, &on_side, i * 20U);
    }
    assert(motion.tilt <= 1000);
    assert(motion.tilt >= 990);   /* ax / (|ax| + 0) = 1.0 -> 1000 */
}

static void test_strike_detection_and_cooldown(void) {
    RingMotion motion;
    ring_motion_init(&motion);

    Mpu6050Sample still = still_sample();
    /* 200 deg/s on two axes: 400 deg/s total, well above the 150 threshold. */
    Mpu6050Sample hit = make(0, 0, (int16_t)ACCEL_1G,
                            (int16_t)(200 * MPU6050_GYRO_LSB_PER_DPS),
                            (int16_t)(200 * MPU6050_GYRO_LSB_PER_DPS),
                            0);

    assert(!ring_motion_update(&motion, &still, 0U));

    /* First strong movement -> one strike. */
    assert(ring_motion_update(&motion, &hit, 20U));
    assert(motion.strikes == 1U);
    assert(motion.shake);

    /* Still moving -> the same strike must not count twice. */
    assert(!ring_motion_update(&motion, &hit, 40U));
    assert(motion.strikes == 1U);

    /* Calm down below the release threshold -> shake ends, no new strike. */
    assert(!ring_motion_update(&motion, &still, 60U));
    assert(!motion.shake);

    /* New movement inside the 350 ms cooldown -> no strike. */
    assert(!ring_motion_update(&motion, &hit, 80U));
    assert(motion.strikes == 1U);
    assert(motion.shake);

    (void)ring_motion_update(&motion, &still, 100U);
    assert(!motion.shake);

    /* After the cooldown -> the next strike counts. */
    assert(ring_motion_update(&motion, &hit, 500U));
    assert(motion.strikes == 2U);
}

static void test_strike_threshold_boundary(void) {
    RingMotion motion;

    /* Just below the threshold: no strike. */
    ring_motion_init(&motion);
    Mpu6050Sample below = make(0, 0, (int16_t)ACCEL_1G,
                               (int16_t)(RING_MOTION_STRIKE_RAW - 1), 0, 0);
    assert(!ring_motion_update(&motion, &below, 0U));
    assert(motion.strikes == 0U);

    /* Exactly at the threshold: strike. */
    ring_motion_init(&motion);
    Mpu6050Sample at = make(0, 0, (int16_t)ACCEL_1G,
                            (int16_t)RING_MOTION_STRIKE_RAW, 0, 0);
    assert(ring_motion_update(&motion, &at, 0U));
    assert(motion.strikes == 1U);
}

static void test_release_hysteresis(void) {
    RingMotion motion;
    ring_motion_init(&motion);

    Mpu6050Sample hit = make(0, 0, (int16_t)ACCEL_1G,
                             (int16_t)(200 * MPU6050_GYRO_LSB_PER_DPS), 0, 0);
    /* Between release (60) and strike (150) deg/s. */
    Mpu6050Sample middle = make(0, 0, (int16_t)ACCEL_1G,
                                (int16_t)(100 * MPU6050_GYRO_LSB_PER_DPS), 0, 0);

    assert(ring_motion_update(&motion, &hit, 0U));
    assert(motion.shake);

    /* Medium movement is not enough to end a shake... */
    assert(!ring_motion_update(&motion, &middle, 20U));
    assert(motion.shake);

    /* ...but it also does not produce a new strike. */
    assert(motion.strikes == 1U);
}

static void test_swing_strength(void) {
    RingMotion motion;
    ring_motion_init(&motion);

    Mpu6050Sample moving = make(0, 0, (int16_t)ACCEL_1G,
                                (int16_t)(200 * MPU6050_GYRO_LSB_PER_DPS),
                                (int16_t)(200 * MPU6050_GYRO_LSB_PER_DPS),
                                0);

    for (uint32_t i = 0U; i < 40U; i++) {
        (void)ring_motion_update(&motion, &moving, i * 20U);
    }
    assert(abs32((int32_t)ring_motion_swing_dps(&motion) - 400) <= 2);
}

static void test_null_arguments(void) {
    RingMotion motion;
    ring_motion_init(&motion);
    Mpu6050Sample s = still_sample();
    assert(!ring_motion_update(0, &s, 0U));
    assert(!ring_motion_update(&motion, 0, 0U));
}

int main(void) {
    test_still_ring();
    test_tilt_follows_accel_x();
    test_tilt_ignores_noise();
    test_tilt_full_scale_is_bounded();
    test_strike_detection_and_cooldown();
    test_strike_threshold_boundary();
    test_release_hysteresis();
    test_swing_strength();
    test_null_arguments();
    printf("RingConController ring_motion tests PASSED!\n");
    return 0;
}
