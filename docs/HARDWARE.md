# Hardware guide

Target board: STM32F103C8T6 "Blue Pill" (LQFP48, 64 KB flash, 20 KB SRAM,
8 MHz HSE crystal fitted, onboard LED on PC13, onboard 3.3 V LDO fed from the
5 V pin or USB).

A drawn version of everything below is in
[schematic/wiring.svg](schematic/wiring.svg).

## Pin map

| MCU pin | Direction | Mode (CNF:MODE) | Net | Notes |
|---------|-----------|------------------|-----|-------|
| PA0  | in  | analog (`0b0000`) | `SENSE` | ADC1_IN0, sensor AOUT |
| PB0  | out | push-pull 2 MHz (`0b0010`) | `PUMP_CTL` | relay module IN |
| PB6  | AF  | AF open-drain 50 MHz (`0b1111`) | `SCL` | I2C1 SCL (default map) |
| PB7  | AF  | AF open-drain 50 MHz (`0b1111`) | `SDA` | I2C1 SDA (default map) |
| PC13 | out | push-pull 2 MHz (`0b0010`) | `LED` | onboard LED, **active low** |

2 MHz output speed is chosen for PB0/PC13 on purpose: slower edges mean less
ringing and EMI on wires that leave the board, and a relay coil does not need
nanosecond edges.

## Connections

### Capacitive Soil Moisture Sensor v1.2

| Sensor pin | Connect to |
|------------|------------|
| VCC | Blue Pill **3.3 V** |
| GND | GND |
| AOUT | **PA0** |

Powered from 3.3 V so AOUT can never exceed the MCU's analog rail (PA0 is
*not* a 5 V-tolerant pin). The v1.2 probe's TLC555-based oscillator works fine
at 3.3 V; output spans roughly 1.1–2.6 V between saturated and dry, which the
calibration in `config.h` maps to 0–100 %.

Mount the probe vertically in the pot up to (not past) the marked line, a few
centimeters away from the dripper outlet so it measures bulk soil, not the
fresh stream.

### Relay module + pump

| Relay pin | Connect to |
|-----------|------------|
| VCC (coil/logic) | external **5 V** supply |
| GND | common ground |
| IN | **PB0** |
| COM | external 5 V supply **+** |
| NO | pump **+** |

| Pump wire | Connect to |
|-----------|------------|
| + | relay **NO** |
| − | external supply GND |

- The pump switches through the **normally-open** contact, so a controller
  reset, a disconnected signal wire or a dead MCU all leave the pump OFF.
- Most single-channel modules are **active-low** (IN to GND = relay on). The
  firmware default matches; set `RELAY_ACTIVE_LOW 0` in `config.h` for an
  active-high board.
- **Flyback/protection:** a relay coil is an inductor; interrupting its
  current produces a high-voltage spike. Ready-made relay modules already
  contain the driver transistor and a flyback diode (usually a 1N4007 or
  1N4148 across the coil) — verify yours does before trusting it. If you ever
  drive a *bare* relay or the pump motor directly from a transistor instead,
  a flyback diode across the coil/motor (cathode to +5 V) is mandatory, and a
  100 nF ceramic across the pump motor terminals helps tame brush noise.
- Prefer an **opto-isolated** module (separate VCC/JD-VCC jumper): it keeps
  relay coil current and switching transients off the MCU supply entirely.

### Power

- Pump and relay coil run from a dedicated 5 V supply rated ≥1 A (a small
  motor's start-up inrush is several times its running current).
- The Blue Pill can be powered from the same 5 V supply via its 5 V pin (the
  onboard LDO makes 3.3 V), or from USB during development. **Never drive the
  pump from the Blue Pill's 5 V rail**: the inrush will brown out the LDO and
  the motor noise lands directly in the ADC reference.
- **All grounds must be common** — sensor, OLED, relay module, external
  supply and Blue Pill. Without a common ground the relay input level and the
  ADC reading are both undefined.
- Keep the sensor's AOUT wire short and away from the pump leads; it is a
  high-ish impedance analog line. A 100 nF capacitor from PA0 to GND at the
  board is a worthwhile addition for long probe cables.

### SSD1306 OLED (optional)

| OLED pin | Connect to |
|----------|------------|
| VCC | Blue Pill **3.3 V** |
| GND | GND |
| SCK/SCL | **PB6** |
| SDA | **PB7** |

Standard modules include 4.7 kΩ pull-ups to VCC on both lines — required,
since the MCU pins are open-drain. I2C address 0x3C (change `OLED_I2C_ADDR`
if your module straps SA0 high = 0x3D). If no display is fitted, either leave
`OLED_ENABLED` set (the firmware probes once, gets no ACK and runs headless)
or set it to 0 to drop the driver from the image entirely.

## ASCII wiring diagram

```
                              +--------------------------+
  Capacitive probe v1.2       |  STM32F103C8T6 Blue Pill |        1-ch 5 V relay module
 +-------------------+        |                          |       +--------------------+
 |               VCC ---------| 3V3                  PB0 |-------| IN                 |
 |               GND ---------| GND                      |       | VCC ----------------------+
 |              AOUT ---------| PA0 (ADC1_IN0)           |   +---| GND                |      |
 +-------------------+        |                          |   |   |                    |      |
                              |     (PC13: onboard LED)  |   |   |  COM ----------------+    |
  0.96" SSD1306 OLED          |                          |   |   |  NO  -------------+  |    |
 +-------------------+        |                          |   |   +------------------|--|----+
 |               VCC ---------| 3V3                      |   |                      |  |    |
 |               GND ---------| GND                  GND |---+--- common ground     |  |    |
 |               SCL ---------| PB6 (I2C1 SCL)        5V |---(opt. board supply)    |  |    |
 |               SDA ---------| PB7 (I2C1 SDA)           |   |                      |  |    |
 +-------------------+        +--------------------------+   |                      |  |    |
                                                             |   5 V pump           |  |    |
                                  external 5 V >= 1 A        |  +-----------+       |  |    |
                                 +------------------+        |  |         + |-------+  |    |
                                 |               +5 |--------(--| (motor)   |   (NO)   |    |
                                 |                  |   +5  |   |         - |---+      |    |
                                 |              GND |-------+---+-----------+   |      |    |
                                 +------------------+ (COM via relay) ----------+------+    |
                                          |                                                 |
                                          +--- also feeds relay VCC ------------------------+
```

(The SVG version is easier on the eyes.)

## SWD programming header

| ST-Link V2 | Blue Pill SWD header |
|------------|----------------------|
| SWDIO | SWDIO (PA13) |
| SWCLK | SWCLK (PA14) |
| GND | GND |
| 3.3 V | 3V3 (only if not otherwise powered) |

Both yellow BOOT jumpers stay at 0 — SWD flashing works in the normal boot
configuration.
