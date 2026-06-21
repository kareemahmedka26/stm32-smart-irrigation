/**
 * @file    i2c.c
 * @brief   I2C1 master-transmit driver for STM32F103 (RM0008, "I2C").
 *
 * Timing derivation (Fast-mode, 400 kHz, PCLK1 = 36 MHz):
 *
 *   CR2.FREQ  = 36            (peripheral clock in MHz)
 *   CCR (F/S=1, DUTY=0):      T_high = CCR * T_pclk1, T_low = 2*CCR*T_pclk1
 *                             => f_scl = 36 MHz / (3 * CCR)
 *                             => CCR = 36e6 / (3 * 400e3) = 30
 *   TRISE     = 300ns * 36MHz + 1 = 11   (max SCL rise time in Fast-mode)
 *
 * Every flag wait is bounded to I2C_TIMEOUT_MS. The classic failure mode
 * -- BUSY stuck high because the slave holds SDA after a glitch, or no
 * pull-ups because the display is unplugged -- therefore degrades into
 * "display dead, plant still watered" instead of a bricked controller.
 */

#include "stm32f1xx.h"
#include "clock.h"
#include "config.h"
#include "gpio.h"
#include "i2c.h"
#include "systick.h"

/* Generous for single-byte waits (a 9-bit frame at 400 kHz is ~23 us);
 * exists purely to bound the damage when the bus is wedged. */
#define I2C_TIMEOUT_MS  5u

/** Wait until (SR1 & mask) != 0. Returns false on timeout or slave NACK. */
static bool wait_sr1(uint32_t mask)
{
    uint32_t start = millis();

    while ((I2C1->SR1 & mask) == 0u) {
        /* A NACK (AF) means the slave is absent or rejected a byte --
         * waiting longer cannot fix that, so bail out immediately. */
        if ((I2C1->SR1 & I2C_SR1_AF) != 0u) {
            return false;
        }
        if ((millis() - start) > I2C_TIMEOUT_MS) {
            return false;
        }
    }
    return true;
}

/** Abort the current transfer: clear the NACK flag, free the bus. */
static void abort_transfer(void)
{
    I2C1->SR1 &= ~I2C_SR1_AF;     /* AF is cleared by writing 0        */
    I2C1->CR1 |= I2C_CR1_STOP;    /* release the bus                   */
}

void i2c1_init(void)
{
    /* I2C requires open-drain pins (the bus is wired-AND; push-pull would
     * fight other drivers and the pull-up resistors). 50 MHz output speed
     * just sets the edge-rate drive; the OLED module provides the 4.7k
     * pull-ups to 3.3 V. Configure pins before enabling the peripheral so
     * the bus never sees undriven AF lines. */
    gpio_init_pin(GPIOB, 6u, GPIO_MODE_AF_OD_50MHZ);  /* SCL */
    gpio_init_pin(GPIOB, 7u, GPIO_MODE_AF_OD_50MHZ);  /* SDA */

    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    /* Software-reset the peripheral first. The errata-famous F1 I2C block
     * can power up with BUSY stuck if the bus lines wiggled during boot;
     * SWRST returns the state machine to idle. */
    I2C1->CR1 = I2C_CR1_SWRST;
    I2C1->CR1 = 0u;

    /* APB1 clock frequency in MHz -- the peripheral needs this to compute
     * its internal timing (setup/hold/TRISE counting). */
    I2C1->CR2 = CLOCK_PCLK1_HZ / 1000000u;            /* 36 */

    /* 400 kHz Fast-mode, DUTY=0 (T_low : T_high = 2 : 1). */
    I2C1->CCR = I2C_CCR_FS | 30u;
    I2C1->TRISE = 11u;

    I2C1->CR1 = I2C_CR1_PE;
}

bool i2c1_write(uint8_t addr7, uint8_t prefix,
                const uint8_t *data, uint32_t len)
{
    uint32_t start = millis();

    /* Wait for a free bus (we are the only master, but BUSY also covers
     * an in-progress STOP condition from our own previous transfer). */
    while ((I2C1->SR2 & I2C_SR2_BUSY) != 0u) {
        if ((millis() - start) > I2C_TIMEOUT_MS) {
            return false;
        }
    }

    /* START, then wait for SB (start bit generated). */
    I2C1->CR1 |= I2C_CR1_START;
    if (!wait_sr1(I2C_SR1_SB)) {
        abort_transfer();
        return false;
    }

    /* Address phase: SB is cleared by reading SR1 (done inside the wait)
     * followed by writing DR. LSB 0 = write direction. */
    I2C1->DR = (uint32_t)(addr7 << 1);
    if (!wait_sr1(I2C_SR1_ADDR)) {
        abort_transfer();          /* no ACK: device absent/unpowered */
        return false;
    }

    /* ADDR is cleared by reading SR1 then SR2 (RM0008 flag-clearing
     * sequence); the casts to void keep -Wunused-* quiet while making
     * the dummy reads explicit. */
    (void)I2C1->SR1;
    (void)I2C1->SR2;

    /* Prefix byte (SSD1306 control byte), then payload. TXE = data
     * register empty, i.e. ready for the next byte. */
    I2C1->DR = prefix;
    for (uint32_t i = 0u; i < len; i++) {
        if (!wait_sr1(I2C_SR1_TXE)) {
            abort_transfer();
            return false;
        }
        I2C1->DR = data[i];
    }

    /* BTF = byte transfer finished: both shift and data registers empty,
     * so a STOP now is guaranteed to come after the last byte's ACK. */
    if (!wait_sr1(I2C_SR1_BTF)) {
        abort_transfer();
        return false;
    }

    I2C1->CR1 |= I2C_CR1_STOP;
    return true;
}
