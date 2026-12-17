#ifndef STM32F103_HAL_BARE_H
#define STM32F103_HAL_BARE_H

#include <stdbool.h>
#include <stdint.h>

/* Default internal HSI clock on STM32F103 reset = 8 MHz */
#define SYSCLK_HZ 8000000UL

void board_init(void);
uint32_t board_millis(void);

/* Busy-wait delay based on the 1 ms SysTick counter */
void board_delay_ms(uint32_t ms);

/* Onboard Blue Pill LED on PC13 (active LOW) */
void board_led_set(bool on);

/* Read one 12-bit sample from ADC1 channel 0 (PA0). Returns false on timeout. */
bool board_adc1_read(uint16_t* raw);

/* Blocking single-byte/string/number TX over USART1 (PA9 = TX, 115200 8N1) */
void uart1_write_char(char c);
void uart1_write_str(const char* str);
void uart1_write_uint(uint32_t value);
void uart1_write_int(int32_t value);

/* Print a number as hex with `digits` digits, e.g. uart1_write_hex(v, 8U). */
void uart1_write_hex(uint32_t value, uint8_t digits);

/* Put Cortex-M3 to sleep until next interrupt (SysTick) */
void board_sleep_wfi(void);

#endif /* STM32F103_HAL_BARE_H */
