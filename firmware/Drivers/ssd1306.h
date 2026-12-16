#ifndef SSD1306_H
#define SSD1306_H

#include <stdbool.h>
#include <stdint.h>

#define SSD1306_ADDRESS 0x3CU

/* 128x64 monochrome OLED over I2C. */
bool ssd1306_init(void);
void ssd1306_clear(void);

/* Draw text using a 5x7 font, one 8-pixel page per row. Returns next x. */
uint8_t ssd1306_draw_text(uint8_t x, uint8_t page, const char *text);
uint8_t ssd1306_draw_uint(uint8_t x, uint8_t page, uint32_t value);

/* Same, but with a leading '-' for negative values. Returns next x. */
uint8_t ssd1306_draw_int(uint8_t x, uint8_t page, int32_t value);

/* Push the 128x64 framebuffer to the display. Returns false on I2C error. */
bool ssd1306_flush(void);

#endif /* SSD1306_H */
