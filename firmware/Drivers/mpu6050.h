#ifndef MPU6050_H
#define MPU6050_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 7-bit address when AD0 is tied to GND (AD0 -> VCC gives 0x69). */
#define MPU6050_ADDRESS 0x68U

/* Full-scale ranges configured by mpu6050_init(). */
#define MPU6050_ACCEL_LSB_PER_G   16384  /* +-2 g   */
#define MPU6050_GYRO_LSB_PER_DPS  131    /* +-250 deg/s */

typedef struct {
    int16_t accel_x;  /* raw LSB, 16384 = 1 g   */
    int16_t accel_y;
    int16_t accel_z;
    int16_t gyro_x;   /* raw LSB, 131 = 1 deg/s */
    int16_t gyro_y;
    int16_t gyro_z;
    int16_t temperature_c10; /* 0.1 deg C units, 245 = 24.5 C */
} Mpu6050Sample;

/**
 * @brief Check WHO_AM_I, wake the chip up and set +-2 g / +-250 deg/s.
 * @return false if the sensor does not answer at 0x68.
 */
bool mpu6050_init(void);

/* Burst-read acceleration, temperature and rotation (14 bytes from 0x3B). */
bool mpu6050_read(Mpu6050Sample *sample);

#ifdef __cplusplus
}
#endif

#endif /* MPU6050_H */
