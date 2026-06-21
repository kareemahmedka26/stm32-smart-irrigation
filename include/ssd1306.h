/**
 * @file    ssd1306.h
 * @brief   SSD1306 128x64 I2C OLED driver with a local framebuffer.
 *
 * All drawing happens in a 1 KB RAM framebuffer; ssd1306_update() then
 * streams the whole buffer to the panel in one I2C transaction. A full
 * framebuffer costs 5% of this part's RAM but makes drawing code trivial
 * and flicker-free, and avoids the read-modify-write problem (the panel's
 * GDDRAM is not readable over I2C).
 */

#ifndef SSD1306_H
#define SSD1306_H

#include <stdbool.h>
#include <stdint.h>

#define SSD1306_WIDTH   128u
#define SSD1306_HEIGHT  64u
#define SSD1306_PAGES   (SSD1306_HEIGHT / 8u)  /* 8 rows of 8 px each */

/**
 * Initialize the panel.
 * @return false if the display does not ACK -- the caller should then
 *         simply stop calling display functions (firmware runs headless).
 */
bool ssd1306_init(void);

/** Clear the framebuffer (does not touch the panel until update). */
void ssd1306_clear(void);

/**
 * Draw a NUL-terminated string at column @p x, page @p page (one page =
 * 8 pixel rows). 6 px per character; clips at the right edge.
 */
void ssd1306_draw_string(uint32_t x, uint32_t page, const char *s);

/**
 * Same, at double size (12 px per character, spans 2 pages) -- used for
 * the headline moisture percentage so it is readable from across a room.
 */
void ssd1306_draw_string_2x(uint32_t x, uint32_t page, const char *s);

/**
 * Push the framebuffer to the panel.
 * @return false on I2C failure (display unplugged mid-run, etc.).
 */
bool ssd1306_update(void);

#endif /* SSD1306_H */
