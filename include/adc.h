/**
 * @file    adc.h
 * @brief   ADC1 driver: single-conversion, software-triggered, polled.
 */

#ifndef ADC_H
#define ADC_H

#include <stdint.h>

/**
 * Power up and self-calibrate ADC1.
 * Requires: clock_init() (ADC clock = 12 MHz) and systick_init()
 * (power-up settling delay) already done.
 */
void adc1_init(void);

/**
 * Run one 12-bit conversion on @p channel (0-15) and return the result
 * (0-4095). Blocks for the conversion time, ~21 us at 239.5 cycles
 * sample time -- negligible against the 500 ms control period, which is
 * why polling was chosen over interrupts/DMA (see README, Design
 * decisions).
 */
uint16_t adc1_read(uint8_t channel);

#endif /* ADC_H */
