#ifndef RING_MOTION_H
#define RING_MOTION_H

#include <stdbool.h>
#include <stdint.h>

#include "mpu6050.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Sum of |gyro x| + |gyro y| + |gyro z|, in raw LSB (131 LSB = 1 deg/s).
 * 150 deg/s starts a "shake", 60 deg/s ends it (hysteresis). */
#define RING_MOTION_STRIKE_RAW  (150 * MPU6050_GYRO_LSB_PER_DPS)
#define RING_MOTION_RELEASE_RAW (60 * MPU6050_GYRO_LSB_PER_DPS)

/* Ignore a second strike this soon after the first one. */
#define RING_MOTION_COOLDOWN_MS 350U

typedef struct {
    int32_t  tilt;           /* -1000..+1000 lean of the ring (0 = level) */
    int32_t  swing;          /* smoothed motion strength, raw LSB          */
    bool     shake;          /* true while the ring is moving fast         */
    uint32_t strikes;        /* how many strikes happened so far          */
    uint32_t last_strike_ms;
} RingMotion;

void ring_motion_init(RingMotion *motion);

/**
 * @brief Turn raw sensor samples into lean, motion strength and strikes.
 * @return true on the sample where a new strike is detected.
 * Call it once per sample (every 20 ms) so timing stays accurate.
 */
bool ring_motion_update(RingMotion *motion, const Mpu6050Sample *sample, uint32_t now_ms);

/* Current motion strength in deg/s (sum of the three axes). */
uint32_t ring_motion_swing_dps(const RingMotion *motion);

#ifdef __cplusplus
}
#endif

#endif /* RING_MOTION_H */
