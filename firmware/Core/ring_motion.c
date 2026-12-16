#include "ring_motion.h"

/* Below this the accelerometer reading is too noisy to mean anything (~0.02 g). */
#define TILT_MIN_SPAN 400

static int32_t abs32(int32_t value) {
    return (value < 0) ? -value : value;
}

void ring_motion_init(RingMotion *motion) {
    motion->tilt = 0;
    motion->swing = 0;
    motion->shake = false;
    motion->strikes = 0U;
    motion->last_strike_ms = 0U;
}

bool ring_motion_update(RingMotion *motion, const Mpu6050Sample *sample, uint32_t now_ms) {
    if ((motion == 0) || (sample == 0)) {
        return false;
    }

    /* Lean angle without atan(): ax / (|ax| + |az|) stays in -1000..+1000 and
     * is 0 when the ring stands upright (gravity on Z). */
    int32_t ax = sample->accel_x;
    int32_t az = sample->accel_z;
    int32_t span = abs32(ax) + abs32(az);

    int32_t tilt_now = 0;
    if (span > TILT_MIN_SPAN) {
        tilt_now = (ax * 1000) / span;
    }

    /* Light smoothing: 25% of the new value per sample. */
    motion->tilt = ((motion->tilt * 3) + tilt_now) / 4;

    /* Motion strength = magnitude of the rotation vector. */
    int32_t swing_now = abs32(sample->gyro_x) + abs32(sample->gyro_y) + abs32(sample->gyro_z);
    motion->swing = ((motion->swing * 3) + swing_now) / 4;

    /* Strike: a strong movement counts once, then the ring has to calm down
     * below the release threshold, and the cooldown has to pass. */
    bool strike = false;

    if (!motion->shake) {
        if (swing_now >= RING_MOTION_STRIKE_RAW) {
            motion->shake = true;

            bool cooling = (motion->strikes > 0U) &&
                           ((now_ms - motion->last_strike_ms) < RING_MOTION_COOLDOWN_MS);
            if (!cooling) {
                motion->strikes++;
                motion->last_strike_ms = now_ms;
                strike = true;
            }
        }
    } else if (swing_now <= RING_MOTION_RELEASE_RAW) {
        motion->shake = false;
    }

    return strike;
}

uint32_t ring_motion_swing_dps(const RingMotion *motion) {
    if (motion->swing <= 0) {
        return 0U;
    }
    return (uint32_t)(motion->swing / MPU6050_GYRO_LSB_PER_DPS);
}
