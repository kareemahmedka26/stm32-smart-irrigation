/*
 * Linker script for STM32F103C8T6 (medium-density, LQFP48)
 *
 *   Flash : 64 KB @ 0x0800_0000
 *   SRAM  : 20 KB @ 0x2000_0000
 *
 * The stack grows down from the top of SRAM (_estack). There is no heap:
 * the firmware performs no dynamic allocation, which removes a whole class
 * of fragmentation/out-of-memory failures from a device that must run
 * unattended for months.
 *
 * Used by the Makefile (arm-none-eabi-gcc) build together with
 * src/startup_stm32f103.c. The PlatformIO build supplies its own script.
 */

ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 64K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}

/* Initial stack pointer = first word of the vector table. */
_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    /* Vector table must be the very first thing in flash: the core reads
     * SP and the reset vector from offset 0 at boot. KEEP() stops
     * --gc-sections from discarding it (nothing references it by name). */
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    /* Exception-unwind tables; empty for C-only -fno-exceptions code but
     * kept so the linker has a home for them if a libc routine emits any. */
    .ARM.exidx :
    {
        *(.ARM.exidx*)
    } > FLASH

    /* Load address of .data in flash; Reset_Handler copies from here. */
    _sidata = LOADADDR(.data);

    /* Initialized data: lives in RAM, initial values stored in flash. */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT> FLASH

    /* Zero-initialized data; cleared by Reset_Handler. */
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM
}
