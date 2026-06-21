/**
 * @file    moisture.c
 * @brief   Soil moisture measurement pipeline.
 *
 * Two-stage filtering:
 *
 *   1. Burst average: MOISTURE_SAMPLES (16) back-to-back conversions are
 *      averaged. This suppresses uncorrelated conversion noise by ~4x
 *      (sqrt(16)) and costs only ~0.3 ms per burst.
 *
 *   2. Exponential moving average across bursts, alpha = 1/8, computed in
 *      fixed point (value scaled by 2^MOISTURE_FILTER_SHIFT, integer-only:
 *      no FPU on a Cortex-M3). This smooths the slow wobble a capacitive
 *      probe shows in damp soil (mains hum pickup, temperature drift).
 *      With a 500 ms sample period the EMA's time constant is ~4 s --
 *      fast enough to track watering, slow enough that one noisy burst
 *      can never toggle the relay by itself. The hysteresis band in the
 *      pump controller is the second line of defense.
 *
 * Percentage conversion is a linear map between the two calibration
 * points from config.h. The probe's response is not perfectly linear in
 * between, but the controller only ever compares against two thresholds,
 * so monotonicity -- which the probe does guarantee -- is all that
 * actually matters.
 */

#include "adc.h"
#include "config.h"
#include "moisture.h"

/* EMA accumulator, stores raw_value << MOISTURE_FILTER_SHIFT. */
static uint32_t s_filt_scaled;

/** One burst: mean of MOISTURE_SAMPLES conversions. */
static uint16_t read_burst(void)
{
    uint32_t sum = 0u;

    for (uint32_t i = 0u; i < MOISTURE_SAMPLES; i++) {
        sum += adc1_read(SENSOR_ADC_CHANNEL);
    }
    return (uint16_t)(sum / MOISTURE_SAMPLES);
}

void moisture_init(void)
{
    /* Seed the EMA with a real reading instead of zero -- otherwise the
     * filter would ramp up from "bone dry" and could fire the pump
     * spuriously for the first few seconds after power-on. */
    s_filt_scaled = (uint32_t)read_burst() << MOISTURE_FILTER_SHIFT;
}

void moisture_sample(void)
{
    /* EMA in fixed point:  filt = filt - filt/2^k + sample
     * (equivalent to y += a*(x - y) with a = 1/2^k, accumulator scaled
     * by 2^k). The decay term must be computed from the OLD accumulator
     * value -- folding the new sample in first would leave a permanent
     * -sample/2^k bias at steady state. */
    s_filt_scaled -= s_filt_scaled >> MOISTURE_FILTER_SHIFT;
    s_filt_scaled += read_burst();
}

uint16_t moisture_raw(void)
{
    return (uint16_t)(s_filt_scaled >> MOISTURE_FILTER_SHIFT);
}

uint8_t moisture_percent(void)
{
    uint16_t raw = moisture_raw();

    /* Capacitive probe: more water -> lower counts, so the map inverts.
     * Clamp first so out-of-calibration readings (probe in air drier than
     * the DRY point, or fully submerged) saturate instead of wrapping. */
    if (raw >= MOISTURE_ADC_DRY) {
        return 0u;
    }
    if (raw <= MOISTURE_ADC_WET) {
        return 100u;
    }
    return (uint8_t)((100u * (MOISTURE_ADC_DRY - raw))
                     / (MOISTURE_ADC_DRY - MOISTURE_ADC_WET));
}
