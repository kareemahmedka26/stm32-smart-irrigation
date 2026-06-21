/**
 * @file    main.c
 * @brief   Smart irrigation controller -- application entry point.
 *
 * Structure: a cooperative, non-blocking main loop. Each "task" owns a
 * timestamp and runs when its period has elapsed; nothing in the loop
 * blocks (the only busy-waits in the whole firmware are microsecond-scale
 * register polls inside the drivers and the one-shot init delays). This
 * keeps the pump safety timing live at all times -- a blocking
 * delay()-style loop would stretch the max-run check by whatever else
 * the loop happened to be doing.
 *
 * Tasks:
 *   - sensor/control @ SENSOR_PERIOD_MS:  sample -> filter -> pump FSM
 *   - display        @ DISPLAY_PERIOD_MS: redraw OLED (skipped if absent)
 *   - status LED     @ every pass:        stateless pattern from millis()
 */

#include "stm32f1xx.h"

#include "adc.h"
#include "clock.h"
#include "config.h"
#include "gpio.h"
#include "i2c.h"
#include "moisture.h"
#include "pump.h"
#include "ssd1306.h"
#include "systick.h"

/* ------------------------------------------------------------------ */
/* Small helpers (no printf: newlib's printf costs ~10 KB of flash and
 * drags in malloc -- absurd for formatting two numbers).              */
/* ------------------------------------------------------------------ */

/** Render @p v as decimal into @p buf, return chars written (no NUL). */
static uint32_t u32_to_str(uint32_t v, char *buf)
{
    char tmp[10];
    uint32_t n = 0u;
    uint32_t len = 0u;

    do {
        tmp[n++] = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v != 0u);

    while (n > 0u) {
        buf[len++] = tmp[--n];
    }
    return len;
}

/* ------------------------------------------------------------------ */
/* Status LED (PC13, active LOW on the Blue Pill)                      */
/* ------------------------------------------------------------------ */

static void led_init(void)
{
    gpio_set(LED_PORT, LED_PIN);  /* preload OFF (active low) ...      */
    gpio_init_pin(LED_PORT, LED_PIN, GPIO_MODE_OUT_PP_2MHZ);  /* ...then enable */
}

static void led_write(bool on)
{
    /* Onboard LED sinks current into PC13: pin low = LED on. */
    gpio_write(LED_PORT, LED_PIN, on ? 0u : 1u);
}

/**
 * LED pattern computed statelessly from the current time -- no counters
 * to update, can be called as often as the loop spins:
 *   watering      : 5 Hz blink (very visible)
 *   safety tripped: 2 short flashes every second (distress signal)
 *   idle          : 25 ms heartbeat blip every 2 s (proof of life)
 */
static void led_task(uint32_t now)
{
    bool on;

    if (pump_is_on()) {
        on = ((now / 100u) & 1u) != 0u;
    } else if (pump_safety_tripped()) {
        uint32_t phase = now % 1000u;
        on = (phase < 60u) || (phase >= 180u && phase < 240u);
    } else {
        on = (now % 2000u) < 25u;
    }
    led_write(on);
}

/* ------------------------------------------------------------------ */
/* OLED screen                                                         */
/* ------------------------------------------------------------------ */

#if OLED_ENABLED
static void display_task(void)
{
    char line[20];
    uint32_t n;
    uint8_t pct = moisture_percent();

    ssd1306_clear();

    /* Title, page 0: 13 chars * 6 px = 78 px, centered. */
    ssd1306_draw_string((SSD1306_WIDTH - 78u) / 2u, 0u, "SOIL MOISTURE");

    /* Headline percentage, double size on pages 2-3. */
    n = u32_to_str(pct, line);
    line[n++] = '%';
    line[n] = '\0';
    ssd1306_draw_string_2x((SSD1306_WIDTH - n * 12u) / 2u, 2u, line);

    /* Pump status, page 5. */
    switch (pump_state()) {
    case PUMP_RUNNING:
        ssd1306_draw_string(34u, 5u, "PUMP: ON");
        break;
    case PUMP_COOLDOWN:
        if (pump_safety_tripped()) {
            ssd1306_draw_string(16u, 5u, "CHECK RESERVOIR!");
        } else {
            ssd1306_draw_string(40u, 5u, "SOAKING");
        }
        break;
    case PUMP_IDLE:
    default:
        ssd1306_draw_string(31u, 5u, "PUMP: OFF");
        break;
    }

    /* Raw ADC counts, page 7 -- this is the calibration readout (see
     * README): note this value in air and in water, put the numbers in
     * config.h, reflash. */
    n = 0u;
    line[n++] = 'R'; line[n++] = 'A'; line[n++] = 'W'; line[n++] = ':';
    n += u32_to_str(moisture_raw(), &line[n]);
    line[n] = '\0';
    ssd1306_draw_string(2u, 7u, line);

    (void)ssd1306_update();  /* failure tolerated: display is cosmetic */
}
#endif /* OLED_ENABLED */

/* ------------------------------------------------------------------ */

int main(void)
{
    /* Clock tree first (everything else depends on the bus frequencies),
     * then the time base, then peripherals. */
    clock_init();
    systick_init();

    /* Enable every GPIO port clock used by the board in one place.
     * AFIO is enabled alongside as good F1 hygiene (EXTI/remap users
     * need it; costs nothing while unused). */
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN
                  | RCC_APB2ENR_IOPBEN
                  | RCC_APB2ENR_IOPCEN
                  | RCC_APB2ENR_AFIOEN;

    /* Pump first: get the relay into a defined OFF state as early as
     * possible after reset. */
    pump_init();
    led_init();

    /* PA0 as analog input -- disables the digital input Schmitt trigger,
     * which both saves a little current and stops the slowly-moving
     * analog level from making the input stage oscillate. */
    gpio_init_pin(GPIOA, 0u, GPIO_MODE_ANALOG);

    adc1_init();
    moisture_init();

#if OLED_ENABLED
    i2c1_init();
    /* If the panel is absent/unwired this returns false and we simply
     * never talk to it again -- headless operation is fully supported. */
    bool display_ok = ssd1306_init();
#endif

    uint32_t t_sensor = millis();
#if OLED_ENABLED
    uint32_t t_display = millis();
#endif

    for (;;) {
        uint32_t now = millis();

        /* --- sensing + control ----------------------------------- */
        if ((now - t_sensor) >= SENSOR_PERIOD_MS) {
            t_sensor += SENSOR_PERIOD_MS;   /* drift-free rescheduling */
            moisture_sample();
            pump_update(now, moisture_percent());
        }

        /* --- display ---------------------------------------------- */
#if OLED_ENABLED
        if (display_ok && (now - t_display) >= DISPLAY_PERIOD_MS) {
            t_display += DISPLAY_PERIOD_MS;
            display_task();
        }
#endif

        /* --- status LED ------------------------------------------- */
        led_task(now);
    }
}
