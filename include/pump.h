/**
 * @file    pump.h
 * @brief   Pump/relay controller: hysteresis + run-time safety state machine.
 */

#ifndef PUMP_H
#define PUMP_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    PUMP_IDLE,      /* off, watching for moisture < LOW threshold        */
    PUMP_RUNNING,   /* relay energized, watching HIGH threshold + timer  */
    PUMP_COOLDOWN,  /* off, waiting out soak time or safety lockout      */
} pump_state_t;

/**
 * Configure the relay pin and force the relay OFF.
 * Must be called before anything can energize the pump; the GPIOB clock
 * must already be enabled.
 */
void pump_init(void);

/**
 * Advance the state machine. Call once per control period with the
 * current millis() and the filtered moisture percentage.
 */
void pump_update(uint32_t now_ms, uint8_t moisture_pct);

/** True while the relay is energized. */
bool pump_is_on(void);

/** Current controller state (for the display). */
pump_state_t pump_state(void);

/** True if the last stop was a max-run-time safety abort (sticky until
 *  the next successful watering cycle starts). Shown on the display so a
 *  dry reservoir is visible at a glance. */
bool pump_safety_tripped(void);

#endif /* PUMP_H */
