# Bill of materials

Prices are rough 2026 hobby-market figures for a single unit; everything here
is a commodity part available from the usual distributors (Mouser, Digi-Key,
LCSC) or marketplace sellers (AliExpress, Amazon, local electronics shops).

| # | Item | Part / marking | Qty | ~Price | Purchase notes |
|---|------|----------------|-----|--------|----------------|
| 1 | MCU board | STM32F103C8T6 "Blue Pill" (WeAct or generic) | 1 | $3–6 | Verify it is a genuine **STM32F103C8T6** (some clones carry CS32/CH32 chips — they mostly work but differ in ADC behavior and debugger ID). WeAct "Blue Pill Plus" boards are the most consistently genuine. |
| 2 | Soil sensor | Capacitive Soil Moisture Sensor **v1.2** | 1 | $1–3 | Analog output, TLC555-based. Avoid resistive fork sensors (they corrode in weeks). Check the 3-pin header is VCC/GND/AOUT. |
| 3 | Relay | 1-channel 5 V relay module (SRD-05VDC-SL-C based) | 1 | $1–2 | Prefer modules with an optocoupler and a VCC/JD-VCC jumper for isolation. Contacts on these are rated 10 A/250 VAC — vastly overspecified for a 5 V pump, which is fine. |
| 4 | Pump | 5 V mini submersible pump (3–5 V, 100–200 L/h) | 1 | $2–4 | Usually sold with 1 m of silicone tubing. Brushed DC; draws ~150–300 mA running, more at start-up. |
| 5 | Display (optional) | 0.96" OLED 128x64, SSD1306, **I2C** | 1 | $2–4 | 4-pin I2C variant (GND/VCC/SCK/SDA). 3.3 V compatible. Default address 0x3C. |
| 6 | PSU | 5 V / ≥1 A supply (USB charger + stripped cable works) | 1 | $2–5 | Powers pump + relay coil; can also feed the Blue Pill 5 V pin. |
| 7 | Programmer | ST-Link V2 dongle (or clone) | 1 | $3–10 | For SWD flashing/debugging. A genuine ST-LINK/V2 or an STLink-V3MINIE if buying new. |
| 8 | Wiring | Dupont jumper set, female-female + male-female | 1 set | $2 | Plus a small breadboard or screw-terminal board for the power joints. |
| 9 | Misc | 100 nF ceramic capacitors (X7R) | a few | <$1 | One across the pump terminals, optionally one PA0→GND for long sensor leads. |

Total: roughly **$15–25** without the programmer.

## Substitution notes

- **STM32F103CBT6** (128 KB flash) is a drop-in replacement; the firmware uses
  under 4 KB either way. Update `FLASH LENGTH` in `stm32f103c8.ld` if you want
  the linker to know about the extra space.
- A **MOSFET low-side switch** (e.g. AO3400 + flyback diode) can replace the
  relay for a quieter, faster, smaller solution; the firmware only needs
  `RELAY_ACTIVE_LOW` set appropriately. The relay was chosen here because the
  ready-made module needs no soldering and isolates the motor circuit.
- Any analog-output capacitive probe (v1.2, v2.0) works — recalibrate
  `MOISTURE_ADC_DRY` / `MOISTURE_ADC_WET` per probe regardless.
