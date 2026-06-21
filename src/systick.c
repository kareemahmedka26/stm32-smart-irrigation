/**
 * @file    systick.c
 * @brief   SysTick driver: 1 ms tick, millis() and a blocking delay.
 *
 * SysTick is used (rather than TIM2..4) because it is architecturally
 * guaranteed on every Cortex-M, costs no APB peripheral, and one 24-bit
 * down-counter is exactly enough for a millisecond time base. The
 * peripheral timers stay free for future PWM (e.g. proportional valve).
 */

#include "stm32f1xx.h"
#include "clock.h"
#include "systick.h"

/* volatile: written from interrupt context, read from thread context.
 * A 32-bit aligned load/store is atomic on Cortex-M3, so no further
 * locking is needed for a simple monotonically increasing counter. */
static volatile uint32_t s_ticks_ms;

void systick_init(void)
{
    /* Reload for a 1 kHz tick: 72 000 000 / 1000 - 1 = 71 999.
     * Fits easily in SysTick's 24-bit reload register (max 16 777 215). */
    SysTick->LOAD = (CLOCK_SYSCLK_HZ / 1000u) - 1u;
    SysTick->VAL  = 0u; /* clear current count so the first tick is full */

    /* Clock source = core clock (HCLK), interrupt on, counter on. */
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk
                  | SysTick_CTRL_TICKINT_Msk
                  | SysTick_CTRL_ENABLE_Msk;
}

/* Overrides the weak alias in startup_stm32f103.c (Makefile build) or in
 * the framework startup (PlatformIO build). Keep it minimal: a 1 kHz ISR
 * that does more than increment a counter starts eating real CPU time. */
void SysTick_Handler(void)
{
    s_ticks_ms++;
}

uint32_t millis(void)
{
    return s_ticks_ms;
}

void delay_ms(uint32_t ms)
{
    uint32_t start = millis();

    /* Unsigned subtraction is wrap-safe (see header). "< ms" rather than
     * "<= ms" means the delay is between ms-1 and ms in the worst case;
     * init-time consumers pad their argument by 1 where it matters. */
    while ((millis() - start) < ms) {
        /* busy-wait */
    }
}
