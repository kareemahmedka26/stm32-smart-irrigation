/**
 * @file    ssd1306.c
 * @brief   SSD1306 OLED driver (I2C, framebuffer, 5x7 text renderer).
 *
 * Protocol recap (SSD1306 datasheet, section 8.1.5):
 * every I2C transfer starts with a control byte -- 0x00 means "command
 * stream follows", 0x40 means "display data stream follows". The i2c1_write
 * prefix argument carries that control byte so the 1 KB framebuffer can be
 * transmitted in place.
 */

#include <stddef.h>
#include "config.h"
#include "font5x7.h"
#include "i2c.h"
#include "ssd1306.h"

#define CTRL_CMD   0x00u
#define CTRL_DATA  0x40u

/* One bit per pixel, page-major: fb[page * 128 + x], LSB = top row. */
static uint8_t s_fb[SSD1306_WIDTH * SSD1306_PAGES];

/* Initialization sequence -- the datasheet power-on recipe plus the
 * charge-pump enable that bare OLED modules need (they have no external
 * VCC supply for the panel; 0x8D/0x14 turns on the internal boost). */
static const uint8_t init_cmds[] = {
    0xAE,        /* display off during configuration                     */
    0xD5, 0x80,  /* clock divide ratio/oscillator: datasheet default     */
    0xA8, 0x3F,  /* multiplex ratio: 64 rows                             */
    0xD3, 0x00,  /* display offset: none                                 */
    0x40,        /* display start line: 0                                */
    0x8D, 0x14,  /* charge pump ON (required for module-powered panels)  */
    0x20, 0x00,  /* horizontal addressing: pointer auto-wraps page->page,
                    which lets ssd1306_update() send the whole buffer in
                    one burst with no per-page addressing               */
    0xA1,        /* segment remap: flip X so (0,0) is top-left with the
                    header pins at the top -- matches typical mounting   */
    0xC8,        /* COM scan direction: flip Y, same reason              */
    0xDA, 0x12,  /* COM pins: alternating, no remap (128x64 panel)       */
    0x81, 0x7F,  /* contrast: mid-scale                                  */
    0xD9, 0xF1,  /* pre-charge period (charge-pump value per datasheet)  */
    0xDB, 0x40,  /* VCOMH deselect level                                 */
    0xA4,        /* resume display from RAM (not all-on test mode)       */
    0xA6,        /* normal (non-inverted) polarity                       */
    0xAF,        /* display on                                           */
};

/* Window covering the whole panel; sent before each full-buffer update so
 * the data pointer always starts at (0,0) even if a glitch moved it. */
static const uint8_t window_cmds[] = {
    0x21, 0x00, 0x7F,  /* column address range 0..127 */
    0x22, 0x00, 0x07,  /* page address range   0..7   */
};

bool ssd1306_init(void)
{
    if (!i2c1_write(OLED_I2C_ADDR, CTRL_CMD, init_cmds, sizeof init_cmds)) {
        return false;
    }
    ssd1306_clear();
    return ssd1306_update();
}

void ssd1306_clear(void)
{
    for (size_t i = 0u; i < sizeof s_fb; i++) {
        s_fb[i] = 0u;
    }
}

/** Blit one glyph column-by-column; shared by the 1x and 2x renderers. */
static void draw_char(uint32_t x, uint32_t page, char c)
{
    const uint8_t *g = font5x7_glyph(c);

    if (page >= SSD1306_PAGES) {
        return;
    }
    for (uint32_t col = 0u; col < FONT5X7_WIDTH; col++) {
        if ((x + col) >= SSD1306_WIDTH) {
            return;  /* clip at right edge */
        }
        s_fb[page * SSD1306_WIDTH + x + col] = g[col];
    }
}

void ssd1306_draw_string(uint32_t x, uint32_t page, const char *s)
{
    while (*s != '\0') {
        draw_char(x, page, *s++);
        x += FONT5X7_WIDTH + 1u;  /* 1 blank column between characters */
    }
}

/** Double each bit of the low/high nibble into a byte: 0b1010 -> 0b11001100.
 *  Used to pixel-double a glyph column vertically. */
static uint8_t stretch_nibble(uint8_t nib)
{
    uint8_t out = 0u;

    for (uint32_t bit = 0u; bit < 4u; bit++) {
        if ((nib & (1u << bit)) != 0u) {
            out |= (uint8_t)(0x3u << (bit * 2u));
        }
    }
    return out;
}

void ssd1306_draw_string_2x(uint32_t x, uint32_t page, const char *s)
{
    if ((page + 1u) >= SSD1306_PAGES) {
        return;  /* needs two pages of room */
    }

    while (*s != '\0') {
        const uint8_t *g = font5x7_glyph(*s++);

        for (uint32_t col = 0u; col < FONT5X7_WIDTH; col++) {
            uint8_t top = stretch_nibble(g[col] & 0x0Fu);
            uint8_t bot = stretch_nibble((uint8_t)(g[col] >> 4));

            /* Each source column becomes two identical output columns
             * (horizontal doubling) across two pages (vertical doubling). */
            for (uint32_t rep = 0u; rep < 2u; rep++) {
                uint32_t xx = x + col * 2u + rep;

                if (xx >= SSD1306_WIDTH) {
                    return;
                }
                s_fb[page * SSD1306_WIDTH + xx]        = top;
                s_fb[(page + 1u) * SSD1306_WIDTH + xx] = bot;
            }
        }
        x += (FONT5X7_WIDTH + 1u) * 2u;
    }
}

bool ssd1306_update(void)
{
    if (!i2c1_write(OLED_I2C_ADDR, CTRL_CMD, window_cmds, sizeof window_cmds)) {
        return false;
    }
    /* 1025-byte burst (~26 ms at 400 kHz). Blocking, but the main loop's
     * display task runs only every DISPLAY_PERIOD_MS and the control task
     * tolerates far more latency than that (see README timing budget). */
    return i2c1_write(OLED_I2C_ADDR, CTRL_DATA, s_fb, sizeof s_fb);
}
