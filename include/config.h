/**
 * @file    config.h
 * @brief   Central build-time configuration for the smart irrigation firmware.
 *
 * Every tunable lives here so the firmware can be adapted to a different
 * plant, pot size or pump without touching driver or application code.
 * All values are plain #defines so they end up as compile-time constants
 * (no RAM cost, and the optimizer can fold them into the control logic).
 */

#ifndef CONFIG_H
#define CONFIG_H

/* -------------------------------------------------------------------------
 * Pin assignment (single source of truth -- keep docs/HARDWARE.md in sync)
 * ----------------------------------------------------------------------- */
#define SENSOR_ADC_CHANNEL   0u      /* PA0 = ADC1_IN0, capacitive sensor AOUT */

#define PUMP_PORT            GPIOB
#define PUMP_PIN             0u      /* PB0 -> relay module IN                 */

#define LED_PORT             GPIOC
#define LED_PIN              13u     /* Blue Pill onboard LED (active LOW)     */

/* I2C1 is fixed to PB6 (SCL) / PB7 (SDA) in its default (non-remapped)
 * alternate-function mapping; see RM0008 table "I2C1 alternate function". */

/* -------------------------------------------------------------------------
 * Soil moisture calibration (raw 12-bit ADC counts)
 *
 * The capacitive probe reads HIGH when dry and LOW when wet, so DRY > WET.
 * Calibrate per probe: take the on-screen RAW value with the probe in open
 * air (DRY) and in a glass of water up to the marked line (WET).
 * See README "Calibration" for the full procedure.
 * ----------------------------------------------------------------------- */
#define MOISTURE_ADC_DRY     3100u   /* probe in free air                      */
#define MOISTURE_ADC_WET     1350u   /* probe in water up to the line          */

/* -------------------------------------------------------------------------
 * Hysteresis control thresholds (percent of calibrated range)
 *
 * Two separate thresholds prevent relay chatter: a single threshold would
 * make the relay oscillate as readings jitter around it. The band between
 * LOW and HIGH is the "dead zone" in which the pump simply keeps doing
 * whatever it was already doing.
 * ----------------------------------------------------------------------- */
#define MOISTURE_LOW_PCT     35u     /* pump turns ON below this               */
#define MOISTURE_HIGH_PCT    55u     /* pump turns OFF at/above this           */

/* -------------------------------------------------------------------------
 * Pump safety / timing
 *
 * PUMP_MAX_RUN_MS guards against a dry reservoir, a fallen-out probe or a
 * cracked hose: if moisture never rises, the pump would otherwise run
 * forever. After a max-run abort the controller holds off for a long
 * lockout instead of immediately retrying.
 *
 * PUMP_SOAK_MS gives water time to percolate to the probe depth after a
 * normal stop before the controller trusts the reading again.
 * ----------------------------------------------------------------------- */
#define PUMP_MAX_RUN_MS          20000u   /* 20 s  hard limit per watering run */
#define PUMP_SOAK_MS             30000u   /* 30 s  settle time after normal stop */
#define PUMP_SAFETY_LOCKOUT_MS  300000u   /* 5 min hold-off after max-run abort */

/* -------------------------------------------------------------------------
 * Task periods for the cooperative (non-blocking) main loop
 * ----------------------------------------------------------------------- */
#define SENSOR_PERIOD_MS     500u    /* moisture sample + control update rate  */
#define DISPLAY_PERIOD_MS    250u    /* OLED refresh rate                      */

/* -------------------------------------------------------------------------
 * Sensor sampling / filtering
 *
 * Each "sample" is the mean of MOISTURE_SAMPLES back-to-back conversions
 * (kills conversion noise), then fed through an exponential moving average
 * with alpha = 1 / 2^MOISTURE_FILTER_SHIFT (kills slow jitter from the
 * 50/60 Hz field the probe picks up in damp soil).
 * ----------------------------------------------------------------------- */
#define MOISTURE_SAMPLES        16u
#define MOISTURE_FILTER_SHIFT   3u   /* EMA alpha = 1/8                        */

/* -------------------------------------------------------------------------
 * Relay polarity
 *
 * Most cheap single-channel 5 V relay modules are ACTIVE LOW (the on-board
 * transistor/optocoupler conducts when IN is pulled to GND). Set to 0 for
 * an active-high module.
 * ----------------------------------------------------------------------- */
#define RELAY_ACTIVE_LOW     1

/* -------------------------------------------------------------------------
 * OLED display (optional -- firmware runs headless if absent or disabled)
 * ----------------------------------------------------------------------- */
#define OLED_ENABLED         1
#define OLED_I2C_ADDR        0x3Cu   /* SA0 = 0 (default on most modules)      */

#endif /* CONFIG_H */
