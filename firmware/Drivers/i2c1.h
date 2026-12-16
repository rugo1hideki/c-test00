#ifndef I2C1_H
#define I2C1_H

#include <stdbool.h>
#include <stdint.h>

/* I2C1 on PB6 (SCL) / PB7 (SDA), 100 kHz, 7-bit addresses. */
void i2c1_init(void);

/* Write a raw byte stream to a 7-bit address (no register prefix). */
bool i2c1_write(uint8_t address, const uint8_t *data, uint16_t length);

bool i2c1_write_reg(uint8_t address, uint8_t reg, uint8_t value);

/* Read `length` bytes starting from register `reg` using repeated START. */
bool i2c1_read_regs(uint8_t address, uint8_t reg, uint8_t *data, uint16_t length);

#endif /* I2C1_H */
