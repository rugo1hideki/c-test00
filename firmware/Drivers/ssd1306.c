#include "ssd1306.h"
#include "i2c1.h"

#define SSD1306_WIDTH      128U
#define SSD1306_PAGES      8U
#define SSD1306_FB_SIZE    (SSD1306_WIDTH * SSD1306_PAGES)

/* 5x7 ASCII font for characters 0x20..0x5A (space through 'Z'). */
static const uint8_t g_font5x7[59][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, /* space */
    {0x00, 0x00, 0x5F, 0x00, 0x00}, /* ! */
    {0x00, 0x07, 0x00, 0x07, 0x00}, /* " */
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, /* # */
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, /* $ */
    {0x23, 0x13, 0x08, 0x64, 0x62}, /* % */
    {0x36, 0x49, 0x55, 0x22, 0x50}, /* & */
    {0x00, 0x05, 0x03, 0x00, 0x00}, /* ' */
    {0x00, 0x1C, 0x22, 0x41, 0x00}, /* ( */
    {0x00, 0x41, 0x22, 0x1C, 0x00}, /* ) */
    {0x14, 0x08, 0x3E, 0x08, 0x14}, /* * */
    {0x08, 0x08, 0x3E, 0x08, 0x08}, /* + */
    {0x00, 0x50, 0x30, 0x00, 0x00}, /* , */
    {0x08, 0x08, 0x08, 0x08, 0x08}, /* - */
    {0x00, 0x60, 0x60, 0x00, 0x00}, /* . */
    {0x20, 0x10, 0x08, 0x04, 0x02}, /* / */
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, /* 0 */
    {0x00, 0x42, 0x7F, 0x40, 0x00}, /* 1 */
    {0x42, 0x61, 0x51, 0x49, 0x46}, /* 2 */
    {0x21, 0x41, 0x45, 0x4B, 0x31}, /* 3 */
    {0x18, 0x14, 0x12, 0x7F, 0x10}, /* 4 */
    {0x27, 0x45, 0x45, 0x45, 0x39}, /* 5 */
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, /* 6 */
    {0x01, 0x71, 0x09, 0x05, 0x03}, /* 7 */
    {0x36, 0x49, 0x49, 0x49, 0x36}, /* 8 */
    {0x06, 0x49, 0x49, 0x29, 0x1E}, /* 9 */
    {0x00, 0x36, 0x36, 0x00, 0x00}, /* : */
    {0x00, 0x56, 0x36, 0x00, 0x00}, /* ; */
    {0x00, 0x08, 0x14, 0x22, 0x41}, /* < */
    {0x14, 0x14, 0x14, 0x14, 0x14}, /* = */
    {0x41, 0x22, 0x14, 0x08, 0x00}, /* > */
    {0x02, 0x01, 0x51, 0x09, 0x06}, /* ? */
    {0x32, 0x49, 0x79, 0x41, 0x3E}, /* @ */
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, /* A */
    {0x7F, 0x49, 0x49, 0x49, 0x36}, /* B */
    {0x3E, 0x41, 0x41, 0x41, 0x22}, /* C */
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, /* D */
    {0x7F, 0x49, 0x49, 0x49, 0x41}, /* E */
    {0x7F, 0x09, 0x09, 0x09, 0x01}, /* F */
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, /* G */
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, /* H */
    {0x00, 0x41, 0x7F, 0x41, 0x00}, /* I */
    {0x20, 0x40, 0x41, 0x3F, 0x01}, /* J */
    {0x7F, 0x08, 0x14, 0x22, 0x41}, /* K */
    {0x7F, 0x40, 0x40, 0x40, 0x40}, /* L */
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, /* M */
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, /* N */
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, /* O */
    {0x7F, 0x09, 0x09, 0x09, 0x06}, /* P */
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, /* Q */
    {0x7F, 0x09, 0x19, 0x29, 0x46}, /* R */
    {0x46, 0x49, 0x49, 0x49, 0x31}, /* S */
    {0x01, 0x01, 0x7F, 0x01, 0x01}, /* T */
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, /* U */
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, /* V */
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, /* W */
    {0x63, 0x14, 0x08, 0x14, 0x63}, /* X */
    {0x07, 0x08, 0x70, 0x08, 0x07}, /* Y */
    {0x61, 0x51, 0x49, 0x45, 0x43}  /* Z */
};

static uint8_t g_framebuffer[SSD1306_FB_SIZE];

static bool command(uint8_t cmd) {
    uint8_t data[2] = {0x00U, cmd}; /* 0x00 = command stream */
    return i2c1_write(SSD1306_ADDRESS, data, 2U);
}

static void draw_char(uint8_t x, uint8_t page, char c) {
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 32);
    }
    if ((c < ' ') || (c > 'Z')) {
        c = '?';
    }

    const uint8_t *glyph = g_font5x7[(uint8_t)c - 0x20U];
    for (uint8_t col = 0U; col < 5U; col++) {
        uint8_t bits = glyph[col];
        for (uint8_t row = 0U; row < 7U; row++) {
            if ((bits & (1U << row)) != 0U) {
                uint32_t index = (uint32_t)page * SSD1306_WIDTH + x + col;
                if (index < SSD1306_FB_SIZE) {
                    g_framebuffer[index] |= (uint8_t)(1U << row);
                }
            }
        }
    }
}

void ssd1306_clear(void) {
    for (uint16_t i = 0U; i < SSD1306_FB_SIZE; i++) {
        g_framebuffer[i] = 0U;
    }
}

uint8_t ssd1306_draw_text(uint8_t x, uint8_t page, const char *text) {
    if ((text == 0) || (page >= SSD1306_PAGES)) {
        return x;
    }

    while ((*text != '\0') && (x < (SSD1306_WIDTH - 5U))) {
        draw_char(x, page, *text);
        x = (uint8_t)(x + 6U);
        text++;
    }
    return x;
}

uint8_t ssd1306_draw_uint(uint8_t x, uint8_t page, uint32_t value) {
    char digits[10];
    uint32_t count = 0U;

    do {
        digits[count] = (char)('0' + (value % 10U));
        count++;
        value /= 10U;
    } while ((value != 0U) && (count < 10U));

    while (count > 0U) {
        count--;
        draw_char(x, page, digits[count]);
        x = (uint8_t)(x + 6U);
    }
    return x;
}

uint8_t ssd1306_draw_int(uint8_t x, uint8_t page, int32_t value) {
    uint32_t magnitude;

    if (value < 0) {
        draw_char(x, page, '-');
        x = (uint8_t)(x + 6U);
        /* Negating INT32_MIN would overflow, so go through unsigned math. */
        magnitude = (uint32_t)(-(value + 1)) + 1U;
    } else {
        magnitude = (uint32_t)value;
    }

    return ssd1306_draw_uint(x, page, magnitude);
}

bool ssd1306_init(void) {
    static const uint8_t init_sequence[] = {
        0xAEU,       /* display off */
        0xD5U, 0x80U,/* clock divide ratio */
        0xA8U, 0x3FU,/* multiplex ratio 1/64 */
        0xD3U, 0x00U,/* display offset */
        0x40U,       /* start line 0 */
        0x8DU, 0x14U,/* charge pump on */
        0x20U, 0x00U,/* horizontal addressing mode */
        0xA1U,       /* segment remap */
        0xC8U,       /* COM scan direction remapped */
        0xDAU, 0x12U,/* COM pins */
        0x81U, 0xCFU,/* contrast */
        0xD9U, 0xF1U,/* pre-charge period */
        0xDBU, 0x40U,/* VCOMH deselect level */
        0xA4U,       /* display follows RAM */
        0xA6U,       /* normal (not inverted) */
        0xAFU        /* display on */
    };

    for (uint32_t i = 0U; i < (uint32_t)sizeof(init_sequence); i++) {
        if (!command(init_sequence[i])) {
            return false;
        }
    }

    ssd1306_clear();
    return ssd1306_flush();
}

bool ssd1306_flush(void) {
    for (uint8_t page = 0U; page < SSD1306_PAGES; page++) {
        if (!command((uint8_t)(0xB0U | page))) {
            return false;
        }
        if (!command(0x00U)) { /* lower column = 0 */
            return false;
        }
        if (!command(0x10U)) { /* higher column = 0 */
            return false;
        }

        uint8_t data[1U + SSD1306_WIDTH];
        data[0] = 0x40U; /* 0x40 = data stream */
        for (uint16_t i = 0U; i < SSD1306_WIDTH; i++) {
            data[1U + i] = g_framebuffer[(uint16_t)page * SSD1306_WIDTH + i];
        }
        if (!i2c1_write(SSD1306_ADDRESS, data, (uint16_t)sizeof(data))) {
            return false;
        }
    }
    return true;
}
