#include "i2c1.h"
#include "stm32f103_regs.h"

/* APB1 = 8 MHz (HSI, no PLL). 100 kHz standard mode:
 *   CCR   = 8 MHz / (2 * 100 kHz) = 40
 *   TRISE = 8 MHz / 1 MHz + 1     = 9                              */
#define I2C_PCLK1_MHZ    8U
#define I2C_CCR_100KHZ   40U
#define I2C_TRISE_100KHZ 9U

/* Roughly 60 ms per wait at 8 MHz; a byte on a 100 kHz bus takes 90 us. */
#define I2C_TIMEOUT_LOOPS       50000U
/* Short timeout for scanning the bus, so a broken bus does not stall boot. */
#define I2C_PROBE_TIMEOUT_LOOPS 8000U

static I2cStatus g_status = I2C_STATUS_OK;
static uint32_t  g_sr1    = 0U;
static uint32_t  g_sr2    = 0U;
static uint32_t  g_timeout = I2C_TIMEOUT_LOOPS;

static void record(I2cStatus status) {
    g_status = status;
    g_sr1 = I2C1->SR1;
    g_sr2 = I2C1->SR2;
}

I2cStatus i2c1_status(void) {
    return g_status;
}

uint32_t i2c1_last_sr1(void) {
    return g_sr1;
}

uint32_t i2c1_last_sr2(void) {
    return g_sr2;
}

const char *i2c1_status_name(I2cStatus status) {
    switch (status) {
    case I2C_STATUS_OK:    return "ok";
    case I2C_STATUS_BUSY:  return "bus stuck busy";
    case I2C_STATUS_START: return "START not generated";
    case I2C_STATUS_ADDR:  return "address not acknowledged";
    case I2C_STATUS_DATA:  return "data not accepted";
    case I2C_STATUS_RX:    return "no data received";
    case I2C_STATUS_ARG:   return "bad arguments";
    }
    return "unknown";
}

/* Put the peripheral back into a known state (also frees a stuck bus). */
static void reset_peripheral(void) {
    I2C1->CR1  = I2C_CR1_SWRST;
    I2C1->CR1  = 0U;
    I2C1->CR2   = I2C_PCLK1_MHZ;
    I2C1->CCR   = I2C_CCR_100KHZ;
    I2C1->TRISE = I2C_TRISE_100KHZ;
    I2C1->CR1   = I2C_CR1_PE;
}

static bool wait_sr1(uint32_t mask, bool set) {
    for (uint32_t t = g_timeout; t > 0U; t--) {
        bool current = (I2C1->SR1 & mask) != 0U;
        if (current == set) {
            return true;
        }
        /* An address NACK shows up as AF; stop waiting for ADDR right away. */
        if ((mask == I2C_SR1_ADDR) && ((I2C1->SR1 & I2C_SR1_AF) != 0U)) {
            return false;
        }
    }
    return false;
}

/* Wait until the bus is free before generating a START condition. */
static bool wait_idle(void) {
    for (uint32_t t = g_timeout; t > 0U; t--) {
        if ((I2C1->SR2 & I2C_SR2_BUSY) == 0U) {
            return true;
        }
    }
    record(I2C_STATUS_BUSY);
    return false;
}

/* START, address, and (for reads) the ACK/NACK setup for the coming bytes. */
static bool start(uint8_t address, bool read, bool ack) {
    if (!wait_idle()) {
        reset_peripheral();
        if (!wait_idle()) {
            return false;
        }
    }

    /* Clear a leftover acknowledge-failure flag from an earlier NACK. */
    I2C1->SR1 &= ~I2C_SR1_AF;

    I2C1->CR1 |= I2C_CR1_START;
    if (!wait_sr1(I2C_SR1_SB, true)) {
        record(I2C_STATUS_START);
        return false;
    }

    if (read) {
        if (ack) {
            I2C1->CR1 |= I2C_CR1_ACK;
        } else {
            I2C1->CR1 &= ~I2C_CR1_ACK;
        }
    }

    I2C1->DR = (uint16_t)(((uint16_t)address << 1U) | (read ? 1U : 0U));

    if (!wait_sr1(I2C_SR1_ADDR, true)) {
        record(I2C_STATUS_ADDR);
        return false;
    }

    /* Reading SR1 and then SR2 clears ADDR and starts the data phase. */
    (void)I2C1->SR1;
    (void)I2C1->SR2;
    return true;
}

static void stop(void) {
    I2C1->CR1 |= I2C_CR1_STOP;
    /* Let the STOP finish so the next START sees a free bus. */
    for (uint32_t t = 1000U; t > 0U; t--) {
        if ((I2C1->SR2 & I2C_SR2_BUSY) == 0U) {
            return;
        }
    }
}

void i2c1_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    /* PB6/PB7: alternate function open-drain, 50 MHz -> 0xF each.
     * Open-drain needs external pull-ups (see wokwi/diagram.json). */
    GPIOB->CRL &= ~(0xFFU << 24U);
    GPIOB->CRL |=  (0xFFU << 24U);

    reset_peripheral();
    g_status = I2C_STATUS_OK;
}

bool i2c1_write(uint8_t address, const uint8_t *data, uint16_t length) {
    if ((data == 0) || (length == 0U)) {
        record(I2C_STATUS_ARG);
        return false;
    }

    if (!start(address, false, false)) {
        stop();
        return false;
    }

    for (uint16_t i = 0U; i < length; i++) {
        if (!wait_sr1(I2C_SR1_TXE, true)) {
            record(I2C_STATUS_DATA);
            stop();
            return false;
        }
        I2C1->DR = data[i];
    }

    if (!wait_sr1(I2C_SR1_BTF, true)) {
        record(I2C_STATUS_DATA);
        stop();
        return false;
    }

    stop();
    g_status = I2C_STATUS_OK;
    return true;
}

bool i2c1_write_reg(uint8_t address, uint8_t reg, uint8_t value) {
    uint8_t data[2] = {reg, value};
    return i2c1_write(address, data, 2U);
}

bool i2c1_read_regs(uint8_t address, uint8_t reg, uint8_t *data, uint16_t length) {
    if ((data == 0) || (length == 0U)) {
        record(I2C_STATUS_ARG);
        return false;
    }

    /* Phase 1: write the register index. */
    if (!start(address, false, false)) {
        stop();
        return false;
    }
    if (!wait_sr1(I2C_SR1_TXE, true)) {
        record(I2C_STATUS_DATA);
        stop();
        return false;
    }
    I2C1->DR = reg;
    if (!wait_sr1(I2C_SR1_BTF, true)) {
        record(I2C_STATUS_DATA);
        stop();
        return false;
    }

    /* Phase 2: repeated START, then read. ACK everything except the last byte. */
    if (!start(address, true, (bool)(length > 1U))) {
        stop();
        return false;
    }

    if (length == 1U) {
        if (!wait_sr1(I2C_SR1_RXNE, true)) {
            record(I2C_STATUS_RX);
            stop();
            return false;
        }
        data[0] = (uint8_t)I2C1->DR;
    } else {
        /* Read all but the last two bytes one by one. */
        for (uint16_t i = 0U; (uint16_t)(i + 2U) < length; i++) {
            if (!wait_sr1(I2C_SR1_RXNE, true)) {
                record(I2C_STATUS_RX);
                stop();
                return false;
            }
            data[i] = (uint8_t)I2C1->DR;
        }

        /* BTF: the last two bytes are in DR and in the shift register. */
        if (!wait_sr1(I2C_SR1_BTF, true)) {
            record(I2C_STATUS_RX);
            stop();
            return false;
        }
        I2C1->CR1 &= ~I2C_CR1_ACK;               /* NACK the very last byte */
        data[length - 2U] = (uint8_t)I2C1->DR;
        data[length - 1U] = (uint8_t)I2C1->DR;
    }

    stop();
    g_status = I2C_STATUS_OK;
    return true;
}

bool i2c1_probe(uint8_t address) {
    uint32_t saved = g_timeout;
    g_timeout = I2C_PROBE_TIMEOUT_LOOPS;

    bool answered = start(address, false, false);
    stop();

    g_timeout = saved;
    if (answered) {
        g_status = I2C_STATUS_OK;
    }
    return answered;
}
