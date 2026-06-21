/**
 * @file    font5x7.h
 * @brief   Minimal 5x7 bitmap font (digits, A-Z, a few symbols).
 */

#ifndef FONT5X7_H
#define FONT5X7_H

#include <stdint.h>

#define FONT5X7_WIDTH   5u  /* glyph columns (1 blank column added by the
                               renderer for inter-character spacing)      */

/**
 * Return a pointer to the 5 column bytes for @p c.
 *
 * Each byte is one column, LSB = top pixel -- this matches the SSD1306's
 * page memory layout exactly, so a glyph column can be OR-ed straight
 * into the framebuffer with no bit gymnastics.
 *
 * Unsupported characters render as space. Only the glyphs this UI
 * actually uses are stored (digits, upper-case letters and a few
 * symbols), trading full ASCII coverage for ~180 bytes of flash.
 */
const uint8_t *font5x7_glyph(char c);

#endif /* FONT5X7_H */
