/**
 * @file    gpio.c
 * @brief   GPIO pin configuration for the STM32F1 CRL/CRH scheme.
 */

#include "gpio.h"

void gpio_init_pin(GPIO_TypeDef *port, uint32_t pin, uint32_t mode)
{
    /* Pins 0-7 live in CRL, 8-15 in CRH, 4 bits per pin. */
    volatile uint32_t *cr = (pin < 8u) ? &port->CRL : &port->CRH;
    uint32_t shift = (pin & 7u) * 4u;

    /* Read-modify-write of the config register is safe here because all
     * pin configuration happens once, before interrupts are in use. */
    uint32_t val = *cr;
    val &= ~(0xFu << shift);          /* clear the pin's 4-bit field  */
    val |= (mode & 0xFu) << shift;    /* install the new CNF:MODE     */
    *cr = val;
}
