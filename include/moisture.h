/**
 * @file    moisture.h
 * @brief   Soil moisture acquisition: burst-averaged, EMA-filtered,
 *          converted to a calibrated percentage.
 */

#ifndef MOISTURE_H
#define MOISTURE_H

#include <stdint.h>

/** Take the first reading and seed the filter. Call after adc1_init(). */
void moisture_init(void);

/**
 * Acquire one burst (MOISTURE_SAMPLES conversions, averaged) and fold it
 * into the running EMA filter. Call once per SENSOR_PERIOD_MS.
 */
void moisture_sample(void);

/** Filtered raw ADC value (0-4095). Shown on the OLED for calibration. */
uint16_t moisture_raw(void);

/**
 * Filtered moisture as a percentage of the calibrated DRY..WET range,
 * clamped to 0-100. 0 = air-dry, 100 = saturated.
 */
uint8_t moisture_percent(void);

#endif /* MOISTURE_H */
