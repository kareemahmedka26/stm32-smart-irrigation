/**
 * @file    i2c.h
 * @brief   I2C1 master driver (polled, write-only, timeout-protected).
 *
 * Only master-transmit is implemented because the SSD1306 is the single
 * device on the bus and is write-only in this application. Every wait is
 * bounded by a timeout so a missing or hung display can never freeze the
 * irrigation control loop -- the display is cosmetic, the pump is not.
 */

#ifndef I2C_H
#define I2C_H

#include <stdbool.h>
#include <stdint.h>

/**
 * Configure PB6 (SCL) / PB7 (SDA) and bring up I2C1 in Fast-mode (400 kHz).
 * Requires clock_init() (PCLK1 = 36 MHz), systick_init() (timeouts) and
 * the GPIOB clock to be enabled.
 */
void i2c1_init(void);

/**
 * One complete master-transmit transaction:
 *   START, addr+W, @p prefix byte, @p len bytes of @p data, STOP.
 *
 * The separate prefix byte exists for the SSD1306's control byte (0x00 =
 * commands, 0x40 = display data): it lets the caller send "control byte +
 * big framebuffer" without copying the framebuffer into a staging buffer
 * 1 KB of RAM saved on a 20 KB part.
 *
 * @param  addr7  7-bit slave address (unshifted).
 * @return true on success, false on NACK or timeout (bus is released
 *         with a STOP in either failure case).
 */
bool i2c1_write(uint8_t addr7, uint8_t prefix,
                const uint8_t *data, uint32_t len);

#endif /* I2C_H */
