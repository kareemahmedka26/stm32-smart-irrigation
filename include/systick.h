/**
 * @file    systick.h
 * @brief   1 ms system time base built on the Cortex-M3 SysTick timer.
 */

#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

/** Start SysTick with a 1 ms period. Call after clock_init(). */
void systick_init(void);

/**
 * Milliseconds since systick_init().
 *
 * Wraps after ~49.7 days. All consumers must compare durations with
 * unsigned subtraction -- (now - then) >= timeout -- which stays correct
 * across the wrap, instead of comparing absolute deadlines.
 */
uint32_t millis(void);

/**
 * Busy-wait for @p ms milliseconds.
 *
 * ONLY for one-shot init sequencing (ADC power-up, OLED reset time).
 * The control loop must never call this -- it would freeze the pump
 * safety timing. Use millis() timestamps there instead.
 */
void delay_ms(uint32_t ms);

#endif /* SYSTICK_H */
