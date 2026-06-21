/**
 * @file    startup_stm32f103.c
 * @brief   Minimal C startup code for STM32F103 (medium-density devices).
 *
 * Written in C rather than assembly on purpose: nothing here needs
 * instruction-level control, and C keeps the boot path readable and easy
 * to step through in a debugger. The Cortex-M architecture makes this
 * possible because the core loads SP from the first vector-table entry
 * itself -- by the time Reset_Handler runs we already have a valid stack.
 *
 * Boot sequence:
 *   1. Core fetches initial SP (=_estack) and PC (=Reset_Handler) from
 *      address 0x0800_0000 (flash aliased at 0x0).
 *   2. Reset_Handler copies .data initializers from flash to RAM, zeroes
 *      .bss, then calls main(). The symbols come from stm32f103c8.ld.
 *
 * NOTE: this file is used only by the Makefile (arm-none-eabi-gcc) build.
 * The PlatformIO build excludes it (see build_src_filter in platformio.ini)
 * and uses the framework-provided startup instead, so the two build systems
 * never define duplicate vector tables.
 */

#include <stdint.h>

/* Symbols defined by the linker script (stm32f103c8.ld). Their *addresses*
 * are the meaningful values, hence the &-of pattern below. */
extern uint32_t _sidata;  /* start of .data initializers in flash */
extern uint32_t _sdata;   /* start of .data in RAM                */
extern uint32_t _edata;   /* end of .data in RAM                  */
extern uint32_t _sbss;    /* start of .bss in RAM                 */
extern uint32_t _ebss;    /* end of .bss in RAM                   */
extern uint32_t _estack;  /* initial stack pointer (top of RAM)   */

int main(void);

void Reset_Handler(void);

/* All unused handlers alias to an infinite loop. A spin (rather than a
 * silent return) makes faults obvious: attach a debugger, halt, and the
 * PC plus the stacked exception frame tell you exactly what happened. */
void Default_Handler(void)
{
    for (;;) {
        /* Trap here. Inspect SCB->CFSR / stacked PC to diagnose. */
    }
}

#define WEAK_DEFAULT __attribute__((weak, alias("Default_Handler")))

/* Core exceptions. Weak so any module can provide a real implementation
 * simply by defining a function with the same name (SysTick_Handler is
 * implemented in systick.c, for example). */
void NMI_Handler(void)        WEAK_DEFAULT;
void HardFault_Handler(void)  WEAK_DEFAULT;
void MemManage_Handler(void)  WEAK_DEFAULT;
void BusFault_Handler(void)   WEAK_DEFAULT;
void UsageFault_Handler(void) WEAK_DEFAULT;
void SVC_Handler(void)        WEAK_DEFAULT;
void DebugMon_Handler(void)   WEAK_DEFAULT;
void PendSV_Handler(void)     WEAK_DEFAULT;
void SysTick_Handler(void)    WEAK_DEFAULT;

/* Vector table. KEEP()ed by the linker script and placed at the very start
 * of flash so the core finds it at reset. Entries 0..15 are architectural;
 * the remaining 43 are the STM32F103 medium-density peripheral IRQs
 * (RM0008, "Vector table"). None of the peripheral interrupts are used by
 * this firmware -- everything is polled -- so they all map to
 * Default_Handler, which traps if one ever fires unexpectedly. */
__attribute__((used, section(".isr_vector")))
void (* const g_vector_table[16 + 43])(void) = {
    (void (*)(void))((uintptr_t)&_estack), /*  0: Initial stack pointer    */
    Reset_Handler,                         /*  1: Reset                    */
    NMI_Handler,                           /*  2: NMI                      */
    HardFault_Handler,                     /*  3: HardFault                */
    MemManage_Handler,                     /*  4: MemManage                */
    BusFault_Handler,                      /*  5: BusFault                 */
    UsageFault_Handler,                    /*  6: UsageFault               */
    0, 0, 0, 0,                            /*  7-10: Reserved              */
    SVC_Handler,                           /* 11: SVCall                   */
    DebugMon_Handler,                      /* 12: Debug monitor            */
    0,                                     /* 13: Reserved                 */
    PendSV_Handler,                        /* 14: PendSV                   */
    SysTick_Handler,                       /* 15: SysTick                  */

    /* 16..58: WWDG, PVD, TAMPER, RTC, FLASH, RCC, EXTI0..4, DMA1 ch1..7,
     * ADC1_2, USB_HP, USB_LP, EXTI9_5, TIM1 (BRK/UP/TRG/CC), TIM2..4,
     * I2C1/2 (EV+ER), SPI1/2, USART1..3, EXTI15_10, RTCAlarm, USBWakeup */
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler,
};

void Reset_Handler(void)
{
    uint32_t *src;
    uint32_t *dst;

    /* Copy initialized data from flash to RAM. Done word-by-word; the
     * linker script 4-aligns the section boundaries to make this safe. */
    src = &_sidata;
    for (dst = &_sdata; dst < &_edata; ) {
        *dst++ = *src++;
    }

    /* Zero the .bss section -- C guarantees statics start at 0. */
    for (dst = &_sbss; dst < &_ebss; ) {
        *dst++ = 0u;
    }

    main();

    /* main() never returns in this firmware; trap if it ever does. */
    for (;;) {
    }
}
