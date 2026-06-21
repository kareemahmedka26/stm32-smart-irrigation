/**
 * @file    clock.c
 * @brief   RCC setup: 8 MHz HSE crystal -> PLL x9 -> 72 MHz SYSCLK.
 *
 * Register-level walkthrough (RM0008, "Reset and clock control"):
 *
 *   The MCU boots on the 8 MHz internal RC oscillator (HSI). We switch to
 *   the external crystal (HSE) because the HSI's +-1% tolerance and thermal
 *   drift are poor; the crystal gives us an accurate SysTick time base,
 *   which the pump safety timer depends on.
 *
 * Order of operations matters:
 *   1. Start HSE, wait for it to stabilize (HSERDY).
 *   2. Raise flash wait states BEFORE raising the clock -- at 72 MHz the
 *      flash needs 2 wait states (RM0008: 0WS up to 24 MHz, 1WS to 48 MHz,
 *      2WS to 72 MHz). Running fast with too few wait states corrupts
 *      instruction fetches.
 *   3. Program all prescalers and the PLL multiplier while still running
 *      from HSI, so no bus ever sees an out-of-spec frequency.
 *   4. Start the PLL, wait for lock, then switch SYSCLK over and confirm
 *      the switch via the SWS status bits.
 */

#include "stm32f1xx.h"
#include "clock.h"

void clock_init(void)
{
    /* 1. Enable the external 8 MHz crystal oscillator and wait until it is
     *    stable. The Blue Pill always populates this crystal. */
    RCC->CR |= RCC_CR_HSEON;
    while ((RCC->CR & RCC_CR_HSERDY) == 0u) {
        /* A missing/broken crystal hangs here -- acceptable for this
         * application: with no reliable time base we must not run the
         * pump at all, and the watchdog-free hang is easy to spot (the
         * status LED never starts its heartbeat). */
    }

    /* 2. Two flash wait states + prefetch buffer for 72 MHz operation.
     *    FLASH_ACR_LATENCY_1 is the 0b010 (= 2 WS) encoding. */
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_1;

    /* 3. Bus prescalers and PLL source/multiplier, set in one write:
     *      - AHB  = SYSCLK / 1  -> 72 MHz (HPRE  = 0, reset value)
     *      - APB2 = AHB / 1     -> 72 MHz (PPRE2 = 0, reset value)
     *      - APB1 = AHB / 2     -> 36 MHz (APB1 is capped at 36 MHz)
     *      - ADC  = APB2 / 6    -> 12 MHz (ADC is capped at 14 MHz;
     *                              /4 would give 18 MHz = out of spec)
     *      - PLL  = HSE x 9     -> 72 MHz
     *    SW[1:0] is left at 0b00 (HSI) for now; we switch last. */
    RCC->CFGR = RCC_CFGR_PPRE1_DIV2
              | RCC_CFGR_ADCPRE_DIV6
              | RCC_CFGR_PLLSRC
              | RCC_CFGR_PLLMULL9;

    /* 4. Start the PLL and wait for lock. */
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0u) {
    }

    /* 5. Switch SYSCLK to the PLL and wait until the hardware reports the
     *    switch actually happened (SWS mirrors the active source). */
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
    }

    /* HSI could be switched off here to save ~80 uA; it is deliberately
     * left running as the automatic fallback clock in case the hardware
     * clock-security system is ever enabled in a future revision. */
}
