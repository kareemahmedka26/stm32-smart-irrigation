/**
 * @file    pump.c
 * @brief   Pump control state machine.
 *
 *            moisture < LOW                me >= MAX_RUN (safety)
 *   IDLE ----------------------> RUNNING ------------------------+
 *    ^                              |                            |
 *    |                              | moisture >= HIGH           |
 *    |        soak/lockout          v                            |
 *    +--------------------------COOLDOWN <-----------------------+
 *
 * Why each piece exists:
 *
 *  - Hysteresis (LOW/HIGH band): a single threshold plus sensor jitter
 *    equals relay chatter -- audible, hard on the relay contacts and on
 *    the pump motor. With a band, the decision only reverses after a
 *    real change in soil state.
 *
 *  - Max-run safety timer: if the reservoir is empty, the hose pops off,
 *    or the probe falls out of the pot, moisture never rises and a naive
 *    controller runs the pump dry forever (and floods or burns it out).
 *    PUMP_MAX_RUN_MS caps every single run unconditionally.
 *
 *  - Cooldown: water needs time to spread from the outlet to the probe
 *    depth. Re-evaluating immediately after a stop would read "still
 *    dry" and short-cycle. After a safety abort the wait is much longer
 *    (PUMP_SAFETY_LOCKOUT_MS) so an empty reservoir results in a brief
 *    retry every few minutes instead of continuous dry running.
 *
 * All timing uses unsigned millis() subtraction, so the 49.7-day tick
 * wrap cannot produce a stuck or early transition.
 */

#include "config.h"
#include "gpio.h"
#include "pump.h"

static pump_state_t s_state = PUMP_IDLE;
static uint32_t s_t_state;        /* millis() of last state entry        */
static uint32_t s_cooldown_ms;    /* duration of the current cooldown    */
static bool s_safety_tripped;     /* sticky "last stop was a safety abort" */

/** Drive the relay coil, honoring module polarity from config.h. */
static void relay_write(bool energize)
{
#if RELAY_ACTIVE_LOW
    gpio_write(PUMP_PORT, PUMP_PIN, energize ? 0u : 1u);
#else
    gpio_write(PUMP_PORT, PUMP_PIN, energize ? 1u : 0u);
#endif
}

void pump_init(void)
{
    /* Preload the OFF level in ODR *before* switching the pin from its
     * reset state (floating input) to output. Doing it the other way
     * round can blip the relay at boot: the output would briefly drive
     * ODR's reset value (0), which on an active-low module means
     * "pump ON" until the next line of code. */
    relay_write(false);
    gpio_init_pin(PUMP_PORT, PUMP_PIN, GPIO_MODE_OUT_PP_2MHZ);

    s_state = PUMP_IDLE;
    s_t_state = 0u;
    s_safety_tripped = false;
}

static void enter_state(pump_state_t st, uint32_t now_ms)
{
    s_state = st;
    s_t_state = now_ms;
}

void pump_update(uint32_t now_ms, uint8_t moisture_pct)
{
    switch (s_state) {
    case PUMP_IDLE:
        if (moisture_pct < MOISTURE_LOW_PCT) {
            s_safety_tripped = false;   /* new cycle, clear the flag */
            relay_write(true);
            enter_state(PUMP_RUNNING, now_ms);
        }
        break;

    case PUMP_RUNNING:
        /* Safety check FIRST: it must win even if the sensor reading
         * simultaneously claims the soil just became wet. */
        if ((now_ms - s_t_state) >= PUMP_MAX_RUN_MS) {
            relay_write(false);
            s_safety_tripped = true;
            s_cooldown_ms = PUMP_SAFETY_LOCKOUT_MS;
            enter_state(PUMP_COOLDOWN, now_ms);
        } else if (moisture_pct >= MOISTURE_HIGH_PCT) {
            relay_write(false);
            s_cooldown_ms = PUMP_SOAK_MS;
            enter_state(PUMP_COOLDOWN, now_ms);
        }
        break;

    case PUMP_COOLDOWN:
        if ((now_ms - s_t_state) >= s_cooldown_ms) {
            enter_state(PUMP_IDLE, now_ms);
            /* IDLE re-evaluates the thresholds on the next update; no
             * decision is made here so there is exactly one place in the
             * code that can start the pump. */
        }
        break;

    default:
        /* Unreachable; if memory corruption ever lands us here, fail
         * safe: pump off, restart from a known state. */
        relay_write(false);
        enter_state(PUMP_IDLE, now_ms);
        break;
    }
}

bool pump_is_on(void)
{
    return s_state == PUMP_RUNNING;
}

pump_state_t pump_state(void)
{
    return s_state;
}

bool pump_safety_tripped(void)
{
    return s_safety_tripped;
}
