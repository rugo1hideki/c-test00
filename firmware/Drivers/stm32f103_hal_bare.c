#include "stm32f103_hal_bare.h"
#include "stm32f103_regs.h"

/* Bounded busy-waits so a misconfigured peripheral cannot hang the firmware. */
#define UART_TX_TIMEOUT_LOOPS 100000U
#define ADC_TIMEOUT_LOOPS     100000U

static volatile uint32_t g_ms_ticks = 0U;

void SysTick_Handler(void) {
    g_ms_ticks++;
}

void board_init(void) {
    /* 1. Enable peripheral clocks on APB2: AFIO, GPIOA, GPIOC, ADC1, USART1 */
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN |
                    RCC_APB2ENR_IOPAEN |
                    RCC_APB2ENR_IOPCEN |
                    RCC_APB2ENR_ADC1EN |
                    RCC_APB2ENR_USART1EN;

    /* 2. Configure PC13 (Blue Pill LED) as Output Push-Pull 2 MHz: CNF=00, MODE=10 -> 0x2 */
    GPIOC->CRH &= ~(0xFU << 20U);
    GPIOC->CRH |=  (0x2U << 20U);
    board_led_set(false);

    /* 3. Configure PA0 (Ring-Con sensor) as Analog Input (ADC1_IN0): CNF=00, MODE=00 -> 0x0 */
    GPIOA->CRL &= ~(0xFU << 0U);

    /* 4. Configure PA9 (USART1 TX) as AF Push-Pull 50 MHz: CNF=10, MODE=11 -> 0xB */
    GPIOA->CRH &= ~(0xFU << 4U);
    GPIOA->CRH |=  (0xBU << 4U);

    /* 5. Configure USART1 for 115200 8N1 at 8 MHz PCLK2 */
    USART1->BRR = (uint32_t)((SYSCLK_HZ + (115200UL / 2UL)) / 115200UL);
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE;

    /* 6. Configure SysTick for 1 ms tick (8,000,000 / 1000 - 1 = 7999) */
    SysTick->LOAD = (uint32_t)((SYSCLK_HZ / 1000UL) - 1UL);
    SysTick->VAL  = 0U;
    SysTick->CTRL = (1U << 2U) | (1U << 1U) | (1U << 0U); /* CLKSOURCE | TICKINT | ENABLE */

    /* 7. Configure ADC1: single conversion of channel 0, software trigger.
     *    ADCCLK = PCLK2 / 2 = 4 MHz (reset default ADCPRE=00).
     *    SMPR2 = 7 -> 239.5 cycles sample time for channel 0. */
    ADC1->SMPR2 = 7U;
    ADC1->SQR1  = 0U;                         /* 1 conversion in regular sequence */
    ADC1->SQR3  = 0U;                         /* first conversion = channel 0 */
    ADC1->CR2   = ADC_CR2_EXTSEL_SWSTART |
                  ADC_CR2_EXTTRIG |
                  ADC_CR2_ADON;
    /* Let the ADC power up (tSTAB) before the first conversion. */
    for (volatile uint32_t i = 0U; i < 1000U; i++) {
    }
}

uint32_t board_millis(void) {
    return g_ms_ticks;
}

void board_delay_ms(uint32_t ms) {
    uint32_t start = g_ms_ticks;
    while ((g_ms_ticks - start) < ms) {
        /* SysTick keeps counting while we spin here. */
    }
}

void board_led_set(bool on) {
    /* PC13 is active LOW on Blue Pill */
    if (on) {
        GPIOC->BSRR = (1U << (13U + 16U)); /* Reset bit 13 -> 0V -> LED ON */
    } else {
        GPIOC->BSRR = (1U << 13U);         /* Set bit 13 -> 3.3V -> LED OFF */
    }
}

bool board_adc1_read(uint16_t *raw) {
    if (raw == 0) {
        return false;
    }

    ADC1->CR2 |= ADC_CR2_SWSTART;
    uint32_t timeout = ADC_TIMEOUT_LOOPS;
    while (((ADC1->SR & ADC_SR_EOC) == 0U) && (timeout > 0U)) {
        timeout--;
    }
    if (timeout == 0U) {
        return false;
    }

    *raw = (uint16_t)(ADC1->DR & 0x0FFFU);
    return true;
}

void uart1_write_char(char c) {
    uint32_t timeout = UART_TX_TIMEOUT_LOOPS;
    while (((USART1->SR & USART_SR_TXE) == 0U) && (timeout > 0U)) {
        timeout--;
    }
    if (timeout == 0U) {
        return; /* UART is not responding; give up instead of hanging */
    }
    USART1->DR = (uint8_t)c;
}

void uart1_write_str(const char *str) {
    if (str == 0) {
        return;
    }
    while (*str != '\0') {
        uart1_write_char(*str);
        str++;
    }
}

void uart1_write_uint(uint32_t value) {
    char digits[10];
    uint32_t count = 0U;

    do {
        digits[count] = (char)('0' + (value % 10U));
        count++;
        value /= 10U;
    } while (value != 0U);

    while (count > 0U) {
        count--;
        uart1_write_char(digits[count]);
    }
}

void uart1_write_int(int32_t value) {
    if (value < 0) {
        uart1_write_char('-');
        /* Avoid signed overflow for INT32_MIN */
        uart1_write_uint((uint32_t)(-(value + 1)) + 1U);
    } else {
        uart1_write_uint((uint32_t)value);
    }
}

void uart1_write_hex(uint32_t value, uint8_t digits) {
    static const char hex_digits[] = "0123456789ABCDEF";

    if (digits == 0U) {
        return;
    }
    if (digits > 8U) {
        digits = 8U;
    }

    for (uint8_t i = digits; i > 0U; i--) {
        uint32_t shift = (uint32_t)(i - 1U) * 4U;
        uart1_write_char(hex_digits[(value >> shift) & 0xFU]);
    }
}

void board_sleep_wfi(void) {
    __asm volatile ("wfi");
}
