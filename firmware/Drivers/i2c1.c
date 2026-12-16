#include "i2c1.h"
#include "stm32f103_regs.h"

#define I2C_TIMEOUT_LOOPS 100000U

static bool wait_flag(uint32_t mask, bool set) {
    uint32_t timeout = I2C_TIMEOUT_LOOPS;
    while (timeout > 0U) {
        bool current = (I2C1->SR1 & mask) != 0U;
        if (current == set) {
            return true;
        }
        timeout--;
    }
    return false;
}

static void clear_addr_flag(void) {
    /* Reading SR1 then SR2 clears ADDR. */
    (void)I2C1->SR1;
    (void)I2C1->SR2;
}

static bool start(uint8_t address, bool read) {
    /* Clear a pending acknowledge-failure flag from a previous transaction. */
    I2C1->SR1 &= ~I2C_SR1_AF;

    I2C1->CR1 |= I2C_CR1_START;
    if (!wait_flag(I2C_SR1_SB, true)) {
        return false;
    }

    I2C1->DR = (uint16_t)(((uint16_t)address << 1U) | (read ? 1U : 0U));
    if (!wait_flag(I2C_SR1_ADDR, true)) {
        return false;
    }

    clear_addr_flag();
    return true;
}

static void stop(void) {
    I2C1->CR1 |= I2C_CR1_STOP;
}

void i2c1_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    /* PB6/PB7: alternate function open-drain, 50 MHz -> 0xF each. */
    GPIOB->CRL &= ~(0xFFU << 24U);
    GPIOB->CRL |=  (0xFFU << 24U);

    /* Reset I2C1 state machine. */
    I2C1->CR1 = I2C_CR1_SWRST;
    I2C1->CR1 = 0U;

    /* 8 MHz APB1 clock, 100 kHz standard mode. */
    I2C1->CR2   = 8U;
    I2C1->CCR   = 40U;
    I2C1->TRISE = 9U;
    I2C1->CR1   = I2C_CR1_PE;
}

bool i2c1_write(uint8_t address, const uint8_t *data, uint16_t length) {
    if ((data == 0) || (length == 0U)) {
        return false;
    }

    if (!start(address, false)) {
        stop();
        return false;
    }

    for (uint16_t i = 0U; i < length; i++) {
        if (!wait_flag(I2C_SR1_TXE, true)) {
            stop();
            return false;
        }
        I2C1->DR = data[i];
    }

    if (!wait_flag(I2C_SR1_BTF, true)) {
        stop();
        return false;
    }

    stop();
    return true;
}

bool i2c1_write_reg(uint8_t address, uint8_t reg, uint8_t value) {
    uint8_t data[2] = {reg, value};
    return i2c1_write(address, data, 2U);
}

bool i2c1_read_regs(uint8_t address, uint8_t reg, uint8_t *data, uint16_t length) {
    if ((data == 0) || (length == 0U)) {
        return false;
    }

    /* Phase 1: write the register address. */
    if (!start(address, false)) {
        stop();
        return false;
    }
    if (!wait_flag(I2C_SR1_TXE, true)) {
        stop();
        return false;
    }
    I2C1->DR = reg;
    if (!wait_flag(I2C_SR1_BTF, true)) {
        stop();
        return false;
    }

    /* Phase 2: repeated START for reading. */
    I2C1->CR1 |= I2C_CR1_START;
    if (!wait_flag(I2C_SR1_SB, true)) {
        stop();
        return false;
    }
    I2C1->DR = (uint16_t)(((uint16_t)address << 1U) | 1U);
    if (!wait_flag(I2C_SR1_ADDR, true)) {
        stop();
        return false;
    }
    clear_addr_flag();

    for (uint16_t i = 0U; i < length; i++) {
        if (i == (uint16_t)(length - 1U)) {
            I2C1->CR1 &= ~I2C_CR1_ACK; /* NACK the last byte */
        } else {
            I2C1->CR1 |= I2C_CR1_ACK;
        }
        if (!wait_flag(I2C_SR1_RXNE, true)) {
            stop();
            return false;
        }
        data[i] = (uint8_t)I2C1->DR;
    }

    stop();
    return true;
}
