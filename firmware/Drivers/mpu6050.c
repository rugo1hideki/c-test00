#include "mpu6050.h"
#include "i2c1.h"
#include "stm32f103_hal_bare.h"

/* Register map (only the registers we use). */
#define REG_CONFIG       0x1AU
#define REG_GYRO_CONFIG  0x1BU
#define REG_ACCEL_CONFIG 0x1CU
#define REG_ACCEL_XOUT_H 0x3BU
#define REG_PWR_MGMT_1   0x6BU
#define REG_WHO_AM_I     0x75U

#define WHO_AM_I_VALUE   0x68U

/* MPU6050 sends big-endian 16-bit values. */
static int16_t be16(const uint8_t *p) {
    uint16_t value = (uint16_t)((uint16_t)p[0] << 8) | (uint16_t)p[1];
    return (int16_t)value;
}

bool mpu6050_init(void) {
    uint8_t id = 0U;
    if (!i2c1_read_regs(MPU6050_ADDRESS, REG_WHO_AM_I, &id, 1U)) {
        return false;
    }
    if (id != WHO_AM_I_VALUE) {
        return false;
    }

    /* Clear SLEEP so the chip starts measuring (internal 8 MHz oscillator). */
    if (!i2c1_write_reg(MPU6050_ADDRESS, REG_PWR_MGMT_1, 0x00U)) {
        return false;
    }
    board_delay_ms(10U);

    /* Digital low-pass ~44 Hz: smooths the gyro so thresholds are stable. */
    if (!i2c1_write_reg(MPU6050_ADDRESS, REG_CONFIG, 0x03U)) {
        return false;
    }
    /* +-250 deg/s and +-2 g: the most sensitive ranges. */
    if (!i2c1_write_reg(MPU6050_ADDRESS, REG_GYRO_CONFIG, 0x00U)) {
        return false;
    }
    if (!i2c1_write_reg(MPU6050_ADDRESS, REG_ACCEL_CONFIG, 0x00U)) {
        return false;
    }

    return true;
}

bool mpu6050_read(Mpu6050Sample *sample) {
    if (sample == 0) {
        return false;
    }

    /* One burst read: accel XYZ (6) + temperature (2) + gyro XYZ (6). */
    uint8_t buffer[14];
    if (!i2c1_read_regs(MPU6050_ADDRESS, REG_ACCEL_XOUT_H, buffer, (uint16_t)sizeof(buffer))) {
        return false;
    }

    sample->accel_x = be16(&buffer[0]);
    sample->accel_y = be16(&buffer[2]);
    sample->accel_z = be16(&buffer[4]);

    /* Datasheet: 340 LSB per deg C, +36.53 deg C offset -> 0.1 deg C units. */
    sample->temperature_c10 = (int16_t)((be16(&buffer[6]) / 34) + 368);

    sample->gyro_x = be16(&buffer[8]);
    sample->gyro_y = be16(&buffer[10]);
    sample->gyro_z = be16(&buffer[12]);

    return true;
}
