/**
 * @file    gpio.h
 * @brief   Thin GPIO helper layer for the STM32F1 CRL/CRH pin-config scheme.
 *
 * The F1 family configures each pin with a 4-bit field (CNF[1:0]:MODE[1:0])
 * packed 8-per-register into CRL (pins 0-7) and CRH (pins 8-15). This
 * module hides that packing; the mode constants below are the literal
 * 4-bit encodings from RM0008 so the datasheet maps 1:1 onto the code.
 */

#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>
#include "stm32f1xx.h"

/* 4-bit CNF:MODE encodings (RM0008, GPIO register description).
 * Naming: direction _ driver type _ speed. */
#define GPIO_MODE_ANALOG        0x0u  /* CNF=00 MODE=00: analog in (ADC)    */
#define GPIO_MODE_IN_FLOATING   0x4u  /* CNF=01 MODE=00: floating input     */
#define GPIO_MODE_IN_PULL       0x8u  /* CNF=10 MODE=00: input w/ pull-up/dn
                                         (direction chosen via ODR bit)     */
#define GPIO_MODE_OUT_PP_2MHZ   0x2u  /* CNF=00 MODE=10: push-pull, 2 MHz   */
#define GPIO_MODE_OUT_PP_50MHZ  0x3u  /* CNF=00 MODE=11: push-pull, 50 MHz  */
#define GPIO_MODE_OUT_OD_2MHZ   0x6u  /* CNF=01 MODE=10: open-drain, 2 MHz  */
#define GPIO_MODE_AF_PP_50MHZ   0xBu  /* CNF=10 MODE=11: AF push-pull       */
#define GPIO_MODE_AF_OD_50MHZ   0xFu  /* CNF=11 MODE=11: AF open-drain (I2C)*/

/**
 * Configure one pin. The port clock (RCC_APB2ENR_IOPxEN) must already be
 * enabled by the caller -- clock gating is a board-level decision made
 * once in main(), not something a pin helper should keep re-doing.
 */
void gpio_init_pin(GPIO_TypeDef *port, uint32_t pin, uint32_t mode);

/* Set/clear via BSRR/BRR: single-cycle, atomic write-only registers, so no
 * read-modify-write race against interrupt code touching the same port. */
static inline void gpio_set(GPIO_TypeDef *port, uint32_t pin)
{
    port->BSRR = (1u << pin);
}

static inline void gpio_clear(GPIO_TypeDef *port, uint32_t pin)
{
    port->BRR = (1u << pin);
}

static inline void gpio_write(GPIO_TypeDef *port, uint32_t pin, uint32_t high)
{
    if (high != 0u) {
        gpio_set(port, pin);
    } else {
        gpio_clear(port, pin);
    }
}

static inline uint32_t gpio_read(GPIO_TypeDef *port, uint32_t pin)
{
    return (port->IDR >> pin) & 1u;
}

#endif /* GPIO_H */
