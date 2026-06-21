# STM32 Smart Irrigation System

Bare-metal firmware for an automatic plant-watering controller built around the
STM32F103C8T6 ("Blue Pill"). A capacitive soil moisture probe is sampled by the
on-chip ADC; a hysteresis controller with a hard run-time safety limit drives a
small submersible pump through a relay; live status is shown on a 0.96" OLED.

No Arduino, no HAL, no RTOS — every peripheral is programmed at register level
through the CMSIS device headers, with a thin self-written driver layer
underneath a small, non-blocking application. Total image size is under 4 KB.

```
 capacitive probe ──► ADC1/PA0 ──► burst avg ──► EMA filter ──► % conversion
                                                                    │
 SSD1306 OLED ◄── I2C1 (PB6/PB7) ◄── display task        hysteresis + safety FSM
                                                                    │
                       5 V pump ◄── relay module ◄── PB0 ◄──────────┘
```

## Features

- 72 MHz clock tree brought up from the 8 MHz crystal by hand (PLL, flash wait
  states, bus prescalers), documented step by step in `src/clock.c`.
- ADC1 single-conversion driver with maximum sample time and one-time
  self-calibration; 16-sample burst averaging plus an integer exponential
  moving average for a stable reading in electrically noisy damp soil.
- Hysteresis control (default: pump ON below 35 %, OFF at 55 %) — no relay
  chatter around a single threshold.
- Safety max-run timer (default 20 s) so an empty reservoir, a detached hose or
  a fallen-out probe can never run the pump dry indefinitely; aborts enter a
  5-minute lockout and light a "CHECK RESERVOIR!" warning.
- Soak/cooldown period after each watering so water can percolate to probe
  depth before the controller trusts the reading again.
- Fully non-blocking main loop scheduled off a SysTick `millis()` time base;
  the pump safety timing is never stalled by display or sensor work.
- Optional SSD1306 OLED (live moisture %, pump state, raw ADC counts for
  calibration). The firmware detects an absent display and runs headless.
- Status LED patterns on the onboard PC13 LED: heartbeat blip when idle, 5 Hz
  blink while watering, double-flash when the safety lockout has tripped.
- Builds two ways from the same sources: plain `make` with `arm-none-eabi-gcc`
  (own startup file + linker script) or PlatformIO (`framework = cmsis`).

## Repository layout

```
├── src/                  one .c per responsibility
│   ├── main.c            cooperative main loop, LED + display tasks
│   ├── clock.c           RCC: HSE -> PLL x9 -> 72 MHz
│   ├── systick.c         1 ms time base, millis()/delay_ms()
│   ├── gpio.c            F1 CRL/CRH pin configuration helpers
│   ├── adc.c             ADC1 polled single-conversion driver
│   ├── i2c.c             I2C1 master-transmit, timeout-protected
│   ├── ssd1306.c         OLED framebuffer driver + text renderer
│   ├── font5x7.c         minimal 5x7 bitmap font
│   ├── moisture.c        burst average + EMA + calibrated %
│   ├── pump.c            hysteresis + safety state machine
│   └── startup_stm32f103.c   C startup & vector table (Makefile build)
├── include/              public headers, incl. config.h (all tunables)
├── docs/
│   ├── HARDWARE.md       pin map, wiring, power notes
│   ├── BOM.md            bill of materials
│   ├── DATASHEETS.md     manufacturer documentation links
│   └── schematic/wiring.svg
├── Makefile              arm-none-eabi-gcc build + flash targets
├── platformio.ini        PlatformIO build (framework = cmsis)
└── stm32f103c8.ld        linker script (64 KB flash / 20 KB RAM)
```

## Bill of materials (summary)

| # | Part | Qty | Notes |
|---|------|-----|-------|
| 1 | STM32F103C8T6 "Blue Pill" board | 1 | ARM Cortex-M3, 72 MHz, 64 KB flash |
| 2 | Capacitive Soil Moisture Sensor v1.2 | 1 | analog out, 3.3 V compatible |
| 3 | 1-channel 5 V relay module | 1 | opto-isolated type recommended |
| 4 | 5 V mini submersible pump (3–5 V) | 1 | with silicone tubing |
| 5 | 0.96" SSD1306 I2C OLED, 128x64 | 1 | optional |
| 6 | 5 V / ≥1 A supply + ST-Link V2 | 1+1 | pump supply / programmer |

Full table with example part numbers: [docs/BOM.md](docs/BOM.md).

## Wiring (summary)

| Blue Pill pin | Function | Connects to |
|---------------|----------|-------------|
| PA0  | ADC1_IN0 | Sensor AOUT |
| PB0  | GPIO out | Relay IN |
| PB6  | I2C1 SCL | OLED SCK |
| PB7  | I2C1 SDA | OLED SDA |
| PC13 | GPIO out | Onboard LED (active low) |
| 3.3V | — | Sensor VCC, OLED VCC |
| 5V   | — | Relay VCC (or external 5 V, see below) |
| GND  | — | Sensor, OLED, relay, **and external supply** GND |

The pump runs from its **own 5 V supply** switched through the relay contacts
(COM/NO) — never from the Blue Pill's regulator, which cannot source motor
current and would couple motor noise straight into the ADC. All grounds must
be common. The relay module's on-board driver transistor and flyback diode
protect its coil; see [docs/HARDWARE.md](docs/HARDWARE.md) for the full wiring
description, the inrush/flyback discussion and the schematic.

## Building

### Option A — Makefile (arm-none-eabi-gcc)

Prerequisites: `gcc-arm-none-eabi`, `git`, and `stlink-tools` (for `st-flash`)
or OpenOCD.

```sh
make cmsis     # one-time: fetch ST's CMSIS headers into lib/ (shallow clones)
make           # -> build/irrigation.elf, .bin, .hex (+ size report)
```

### Option B — PlatformIO

```sh
pio run        # fetches toolchain + CMSIS automatically
```

Both builds compile the same drivers and application; only startup file and
linker script differ (see the note in `platformio.ini`).

## Flashing

Connect an ST-Link V2 to the Blue Pill SWD header (SWDIO, SWCLK, GND, 3.3 V).

```sh
make flash         # st-flash --reset write build/irrigation.bin 0x08000000
make flash-ocd     # or: openocd -f interface/stlink.cfg -f target/stm32f1x.cfg ...
pio run -t upload  # PlatformIO route
```

After reset you should see the heartbeat blip on the PC13 LED and, if the OLED
is fitted, the status screen.

## Calibration

Capacitive probes vary unit to unit, so calibrate once per probe:

1. Flash the firmware and power the board with the probe **dry, in free air**.
   Note the `RAW:` value at the bottom of the OLED — this is your dry point
   (typically ~3000–3300).
2. Submerge the probe in a glass of water **up to the marked line** (never past
   the electronics). Note the `RAW:` value — the wet point (typically
   ~1200–1600).
3. Enter both numbers in `include/config.h` as `MOISTURE_ADC_DRY` and
   `MOISTURE_ADC_WET`, rebuild, reflash.
4. Optionally tune `MOISTURE_LOW_PCT` / `MOISTURE_HIGH_PCT` for your plant and
   `PUMP_MAX_RUN_MS` for your pot size (start the pump manually once and time
   how long a sensible watering takes).

Without the OLED, read the same value by attaching a debugger and watching
`s_filt_scaled >> 3` in `moisture.c` (or temporarily enable the display).

## How the control loop works

Every 500 ms the firmware takes a burst of 16 ADC conversions, averages them,
and folds the result into an integer EMA (α = 1/8, time constant ≈ 4 s). The
filtered value is mapped to a percentage between the two calibration points
and fed to a three-state machine:

- **IDLE** — pump off. When moisture drops below `MOISTURE_LOW_PCT`, energize
  the relay and go to RUNNING.
- **RUNNING** — pump on. Stop when moisture reaches `MOISTURE_HIGH_PCT`
  (normal: 30 s soak cooldown) or when `PUMP_MAX_RUN_MS` elapses (safety
  abort: 5 min lockout + warning on display/LED). The safety check is
  evaluated first, unconditionally.
- **COOLDOWN** — pump off, wait out the soak/lockout time, return to IDLE.

## Design decisions

**Bare metal instead of HAL/Arduino.** The application needs five peripherals,
all in their simplest modes. Programming them from RM0008 directly keeps the
image under 4 KB, removes thousands of lines of dependency, and means every
register write in the project can be explained and defended.

**Polling instead of interrupts/DMA for the ADC.** A conversion takes ~21 µs
and happens twice a second (per burst of 16: ~0.3 ms). Interrupt or DMA
plumbing would add state and failure modes to save CPU time nobody needs —
the loop idles >99.9 % of the time as it is. SysTick is the single interrupt
in the system.

**Hysteresis + EMA, belt and braces.** The EMA stops noise from reaching the
controller; the hysteresis band stops even a real, slow drift from toggling
the relay rapidly. Either alone mostly works; together they make relay chatter
structurally impossible.

**Hard max-run timer.** The most damaging failure in an unattended waterer is
not "plant slightly dry" but "pump runs for six hours into a dead probe". The
run timer is checked before the sensor in the RUNNING state so no sensor
condition can override it.

**No heap, no printf.** All memory is static (the largest object is the 1 KB
display framebuffer), so there is nothing to fragment or exhaust over months
of unattended operation. Number formatting is a 15-line helper instead of
newlib's ~10 KB printf.

**Capacitive rather than resistive probe.** Resistive probes pass DC current
through the soil and electrolytically destroy themselves in weeks; capacitive
probes have no exposed metal and survive. The probe's coating also makes the
reading temperature- and fertilizer-tolerant enough for threshold control.

**Active-low relay handling.** Cheap relay boards energize when IN is pulled
low, which inverts the logic *and* means a floating/reset pin can switch the
pump on. The firmware preloads the inactive level into ODR before the pin
leaves its reset (input) state, so the relay never sees even a millisecond
of spurious drive at boot. Polarity is a one-line config switch
(`RELAY_ACTIVE_LOW`).

**Display is expendable.** Every I2C wait is timeout-bounded and every display
call's failure is tolerated. If the OLED is unplugged, shorted, or was never
fitted, watering continues; the display can never take the controller down
with it.

## License

[MIT](LICENSE).
