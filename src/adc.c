/**
 * @file    adc.c
 * @brief   ADC1 single-conversion polling driver (RM0008, "ADC").
 *
 * Design notes:
 *
 *  - 239.5-cycle sample time on the sensor channel. At ADCCLK = 12 MHz a
 *    conversion takes 239.5 + 12.5 = 252 cycles = 21 us. The long sample
 *    window charges the ADC's internal sample-and-hold capacitor fully
 *    even through the sensor's output resistance plus any RC filtering on
 *    the wire, and it averages a little high-frequency noise for free.
 *    Speed is irrelevant here -- the soil changes over minutes, not
 *    microseconds.
 *
 *  - Software trigger via SWSTART (EXTSEL = 0b111 + EXTTRIG). This is the
 *    documented, unambiguous way to start a conversion on demand, as
 *    opposed to the "write ADON twice" technique whose behavior depends
 *    on what else changed in CR2 on the same write.
 *
 *  - The built-in self-calibration is run once at startup (datasheet
 *    recommendation after every power-up); it measures and compensates
 *    the internal capacitor bank's offset error.
 */

#include "stm32f1xx.h"
#include "adc.h"
#include "systick.h"

void adc1_init(void)
{
    /* ADC1 sits on APB2. The ADC prescaler (/6 -> 12 MHz) was already set
     * in clock_init(), before any clock reached the ADC. */
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    /* Maximum sample time (0b111 = 239.5 cycles) for channel 0.
     * SMPR2 holds channels 0-9, three bits each. */
    ADC1->SMPR2 |= ADC_SMPR2_SMP0;

    /* Regular sequence: one conversion (L=0 in SQR1 means length 1);
     * the channel number is written into SQR3 per read. */
    ADC1->SQR1 = 0u;

    /* Select SWSTART as the regular-group trigger and allow external
     * triggering (EXTTRIG must be set for SWSTART to count as a trigger,
     * RM0008 11.3.5). */
    ADC1->CR2 |= ADC_CR2_EXTSEL | ADC_CR2_EXTTRIG;

    /* First ADON write: wake the ADC from power-down... */
    ADC1->CR2 |= ADC_CR2_ADON;

    /* ...then wait t_STAB before calibrating or converting. The datasheet
     * stabilization time is ~1 us; a 2 ms tick-based delay is lavish but
     * this runs exactly once at boot. */
    delay_ms(2u);

    /* Reset calibration registers, then run the self-calibration.
     * Both bits are hardware-cleared on completion. */
    ADC1->CR2 |= ADC_CR2_RSTCAL;
    while ((ADC1->CR2 & ADC_CR2_RSTCAL) != 0u) {
    }
    ADC1->CR2 |= ADC_CR2_CAL;
    while ((ADC1->CR2 & ADC_CR2_CAL) != 0u) {
    }
}

uint16_t adc1_read(uint8_t channel)
{
    /* First (and only) conversion in the regular sequence. */
    ADC1->SQR3 = channel;

    /* Fire the software trigger and poll EOC. 21 us of busy-wait every
     * 500 ms is 0.004% CPU -- interrupt/DMA plumbing would be pure
     * complexity with no payoff at this data rate. */
    ADC1->CR2 |= ADC_CR2_SWSTART;
    while ((ADC1->SR & ADC_SR_EOC) == 0u) {
    }

    /* Reading DR clears EOC. Result is right-aligned 12-bit. */
    return (uint16_t)ADC1->DR;
}
