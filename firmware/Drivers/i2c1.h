#ifndef I2C1_H
#define I2C1_H

#include <stdbool.h>
#include <stdint.h>

/**
 * Why the last transfer failed. Used for diagnostics on the serial port:
 * it tells you whether the problem is the bus (START), the device address
 * (ADDR) or the data phase.
 */
typedef enum {
    I2C_STATUS_OK = 0,
    I2C_STATUS_BUSY,   /* bus stayed busy - usually stuck SDA/SCL                */
    I2C_STATUS_START,  /* START condition never completed                        */
    I2C_STATUS_ADDR,   /* address was not acknowledged (no device / wrong addr)  */
    I2C_STATUS_DATA,   /* device did not accept a data byte                      */
    I2C_STATUS_RX,     /* expected incoming byte never arrived                   */
    I2C_STATUS_ARG     /* bad arguments                                          */
} I2cStatus;

/* I2C1 on PB6 (SCL) / PB7 (SDA), 100 kHz, 7-bit addresses. */
void i2c1_init(void);

/* Result of the most recent operation. */
I2cStatus i2c1_status(void);
const char *i2c1_status_name(I2cStatus status);

/* Register values captured when the last error happened (for debugging). */
uint32_t i2c1_last_sr1(void);
uint32_t i2c1_last_sr2(void);

/* Write a raw byte stream to a 7-bit address (no register prefix). */
bool i2c1_write(uint8_t address, const uint8_t *data, uint16_t length);

/* Write `data[0]` to register `reg`. */
bool i2c1_write_reg(uint8_t address, uint8_t reg, uint8_t value);

/* Read `length` bytes starting from register `reg` using repeated START. */
bool i2c1_read_regs(uint8_t address, uint8_t reg, uint8_t *data, uint16_t length);

/**
 * @brief Bus scan helper: send START + address and check for an ACK.
 * Uses a short timeout so scanning 0x08..0x77 stays fast.
 */
bool i2c1_probe(uint8_t address);

#endif /* I2C1_H */
