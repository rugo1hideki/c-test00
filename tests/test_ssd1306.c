#include "i2c1.h"
#include "ssd1306.h"

#include <assert.h>
#include <stdio.h>

/* ---- Stub I2C layer: record every transaction instead of touching hardware ---- */

#define MAX_TX    64U
#define MAX_BYTES 160U

typedef struct {
    uint8_t  address;
    uint16_t length;
    uint8_t  data[MAX_BYTES];
} Transaction;

static Transaction g_tx[MAX_TX];
static uint32_t    g_tx_count;
static uint32_t    g_byte_count;

bool i2c1_write(uint8_t address, const uint8_t *data, uint16_t length) {
    assert(g_tx_count < MAX_TX);
    assert(length <= MAX_BYTES);

    g_tx[g_tx_count].address = address;
    g_tx[g_tx_count].length  = length;
    for (uint16_t i = 0U; i < length; i++) {
        g_tx[g_tx_count].data[i] = data[i];
    }
    g_tx_count++;
    g_byte_count += length;
    return true;
}

bool i2c1_write_reg(uint8_t address, uint8_t reg, uint8_t value) {
    uint8_t data[2] = {reg, value};
    return i2c1_write(address, data, 2U);
}

bool i2c1_read_regs(uint8_t address, uint8_t reg, uint8_t *data, uint16_t length) {
    (void)address;
    (void)reg;
    for (uint16_t i = 0U; i < length; i++) {
        data[i] = 0U;
    }
    return true;
}

static void reset_stub(void) {
    g_tx_count   = 0U;
    g_byte_count = 0U;
}

/* Return the 128-byte payload of the Nth (0-based) page data transaction. */
static const uint8_t *page_payload(uint32_t page) {
    uint32_t seen = 0U;
    for (uint32_t i = 0U; i < g_tx_count; i++) {
        if ((g_tx[i].length == 129U) && (g_tx[i].data[0] == 0x40U)) {
            if (seen == page) {
                return &g_tx[i].data[1];
            }
            seen++;
        }
    }
    return 0;
}

static bool page_has_pixels(const uint8_t *fb) {
    for (uint16_t i = 0U; i < 128U; i++) {
        if (fb[i] != 0U) {
            return true;
        }
    }
    return false;
}

/* Render `text` at the top-left corner and copy the whole first page out. */
static void render_one(const char *text, uint8_t out[128]) {
    reset_stub();
    ssd1306_clear();
    (void)ssd1306_draw_text(0U, 0U, text);
    assert(ssd1306_flush());

    const uint8_t *fb = page_payload(0U);
    assert(fb != 0);
    for (uint16_t i = 0U; i < 128U; i++) {
        out[i] = fb[i];
    }
}

static void test_init_uploads_blank_screen(void) {
    reset_stub();
    assert(ssd1306_init());

    /* Init ends with one full flush: 8 pages x 4 transactions. */
    assert(g_tx_count > 8U * 4U);
    uint32_t flush_start = g_tx_count - (8U * 4U);

    for (uint32_t i = 0U; i < g_tx_count; i++) {
        assert(g_tx[i].address == SSD1306_ADDRESS);
    }

    /* Everything before the flush is a single 2-byte command transfer. */
    for (uint32_t i = 0U; i < flush_start; i++) {
        assert(g_tx[i].length == 2U);
        assert(g_tx[i].data[0] == 0x00U);
    }

    /* The tail is the blank-screen upload. */
    const uint8_t *fb = page_payload(0U);
    assert(fb != 0);
    assert(page_has_pixels(fb) == false);
}

static void test_flush_layout(void) {
    reset_stub();
    ssd1306_clear();
    assert(ssd1306_flush());

    /* Per page: page-address cmd, column low, column high, 129-byte payload. */
    assert(g_tx_count == 8U * 4U);
    assert(g_byte_count == 8U * (2U + 2U + 2U + 129U));

    for (uint8_t page = 0U; page < 8U; page++) {
        const Transaction *base = &g_tx[(uint32_t)page * 4U];

        assert(base[0].length == 2U);
        assert(base[0].data[0] == 0x00U);                    /* command stream */
        assert(base[0].data[1] == (uint8_t)(0xB0U | page));  /* page address */
        assert(base[1].length == 2U && base[1].data[1] == 0x00U);
        assert(base[2].length == 2U && base[2].data[1] == 0x10U);
        assert(base[3].length == 129U);
        assert(base[3].data[0] == 0x40U);                    /* data stream */

        for (uint16_t i = 0U; i < 128U; i++) {
            assert(base[3].data[1U + i] == 0U);              /* cleared screen */
        }
    }
}

static void test_text_renders_pixels(void) {
    uint8_t fb[128];

    render_one("R", fb);
    assert(page_has_pixels(fb));

    /* Glyph is 5 columns wide, then a 1-column gap and nothing else. */
    for (uint16_t i = 5U; i < 128U; i++) {
        assert(fb[i] == 0U);
    }
}

static void test_lowercase_maps_to_uppercase(void) {
    uint8_t upper[128];
    uint8_t lower[128];

    render_one("A", upper);
    render_one("a", lower);

    for (uint16_t i = 0U; i < 128U; i++) {
        assert(upper[i] == lower[i]);
    }
}

static void test_unknown_char_maps_to_question_mark(void) {
    uint8_t question[128];
    uint8_t other[128];

    render_one("?", question);
    render_one("~", other);

    for (uint16_t i = 0U; i < 128U; i++) {
        assert(question[i] == other[i]);
    }
}

static void test_draw_uint(void) {
    reset_stub();
    ssd1306_clear();
    assert(ssd1306_draw_uint(0U, 2U, 0U) == 6U);     /* "0" */
    assert(ssd1306_draw_uint(0U, 3U, 12345U) == 30U);/* "12345" */
    assert(ssd1306_flush());

    const uint8_t *fb0 = page_payload(2U);
    const uint8_t *fb1 = page_payload(3U);
    assert(fb0 != 0 && fb1 != 0);
    assert(page_has_pixels(fb0));
    assert(page_has_pixels(fb1));
    for (uint16_t i = 6U; i < 128U; i++) {
        assert(fb0[i] == 0U);                        /* only one digit */
    }
}

static void test_draw_int(void) {
    reset_stub();
    ssd1306_clear();
    assert(ssd1306_draw_int(0U, 0U, 0) == 6U);
    assert(ssd1306_draw_int(0U, 1U, 7) == 6U);
    assert(ssd1306_draw_int(0U, 2U, -7) == 12U);     /* '-' + digit */
    assert(ssd1306_draw_int(0U, 3U, -1000) == 30U);  /* '-' + 4 digits */
    assert(ssd1306_flush());

    const uint8_t *fb = page_payload(2U);
    assert(fb != 0);
    /* The minus glyph is a single horizontal line in row 3 of the page. */
    for (uint16_t i = 0U; i < 5U; i++) {
        assert(fb[i] == 0x08U);
    }
    assert(fb[5] == 0U);                             /* gap before the digit */
    assert(fb[6] != 0U);                             /* the digit itself */
}

static void test_text_stops_at_right_edge(void) {
    reset_stub();
    ssd1306_clear();
    /* Lots of text at the right edge must not overflow the framebuffer. */
    (void)ssd1306_draw_text(120U, 7U, "ABCDEFGH");
    assert(ssd1306_flush());

    const uint8_t *fb = page_payload(7U);
    assert(fb != 0);
    for (uint16_t i = 125U; i < 128U; i++) {
        assert(fb[i] == 0U);
    }
}

static void test_empty_text_and_bad_page(void) {
    reset_stub();
    ssd1306_clear();
    assert(ssd1306_draw_text(10U, 0U, "") == 10U);
    assert(ssd1306_draw_text(10U, 9U, "ABC") == 10U); /* page out of range */
    assert(ssd1306_draw_text(10U, 0U, 0) == 10U);
}

int main(void) {
    test_init_uploads_blank_screen();
    test_flush_layout();
    test_text_renders_pixels();
    test_lowercase_maps_to_uppercase();
    test_unknown_char_maps_to_question_mark();
    test_draw_uint();
    test_draw_int();
    test_text_stops_at_right_edge();
    test_empty_text_and_bad_page();
    printf("RingConController ssd1306 tests PASSED!\n");
    return 0;
}
