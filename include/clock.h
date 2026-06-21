/**
 * @file    clock.h
 * @brief   RCC clock-tree configuration (72 MHz SYSCLK from 8 MHz HSE).
 */

#ifndef CLOCK_H
#define CLOCK_H

/* Resulting bus frequencies after clock_init(). Exposed as constants so
 * other drivers (SysTick reload, I2C FREQ field) derive their timing from
 * one place instead of repeating magic numbers. */
#define CLOCK_SYSCLK_HZ   72000000u  /* core, AHB                     */
#define CLOCK_PCLK1_HZ    36000000u  /* APB1 (I2C1, TIM2..4, ...)     */
#define CLOCK_PCLK2_HZ    72000000u  /* APB2 (GPIO, ADC1, USART1, ...)*/
#define CLOCK_ADCCLK_HZ   12000000u  /* ADC clock (PCLK2 / 6)         */

/**
 * Configure the clock tree for maximum rated speed:
 *   HSE 8 MHz -> PLL x9 -> 72 MHz SYSCLK
 *   AHB /1 = 72 MHz, APB1 /2 = 36 MHz (max), APB2 /1 = 72 MHz,
 *   ADC /6 = 12 MHz (must stay <= 14 MHz), flash = 2 wait states.
 *
 * Blocks until HSE and PLL are stable. Must be called before any other
 * peripheral initialization.
 */
void clock_init(void);

#endif /* CLOCK_H */
