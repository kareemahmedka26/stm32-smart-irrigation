# Component documentation

Official manufacturer documentation for every component used in this project.
URLs point at the manufacturers' own sites where such documents exist; the
commodity modules (sensor, relay board) are open/uncontrolled designs, so the
closest authoritative documents are listed for those.

| Component | Document | Manufacturer | URL |
|-----------|----------|--------------|-----|
| STM32F103C8T6 | Datasheet (DS5319) | STMicroelectronics | <https://www.st.com/resource/en/datasheet/stm32f103c8.pdf> |
| STM32F103C8T6 | **RM0008** reference manual (registers — the primary document this firmware was written against) | STMicroelectronics | <https://www.st.com/resource/en/reference_manual/rm0008-stm32f101xx-stm32f102xx-stm32f103xx-stm32f105xx-and-stm32f107xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf> |
| STM32F103C8T6 | PM0056 Cortex-M3 programming manual (SysTick, NVIC, core registers) | STMicroelectronics | <https://www.st.com/resource/en/programming_manual/pm0056-stm32f10xxx20xxx21xxxl1xxxx-cortexm3-programming-manual-stmicroelectronics.pdf> |
| STM32F103C8T6 | Flash programming manual (PM0075) | STMicroelectronics | <https://www.st.com/resource/en/programming_manual/pm0075-stm32f10xxx-flash-memory-microcontrollers-stmicroelectronics.pdf> |
| Capacitive Soil Moisture Sensor v1.2 | No single official datasheet — it is an open hardware design built around a 555 timer; the authoritative part document is the TLC555 datasheet | Texas Instruments | <https://www.ti.com/lit/ds/symlink/tlc555.pdf> |
| Capacitive Soil Moisture Sensor v1.2 | XC6206 3.3 V LDO (the sensor's onboard regulator, relevant when powering at 3.3 V) | Torex | <https://www.torexsemi.com/file/xc6206/XC6206.pdf> |
| Relay module (1-ch, 5 V) | SRD-05VDC-SL-C relay datasheet (the relay fitted to virtually all of these modules) | Songle | <https://www.circuitbasics.com/wp-content/uploads/2015/11/SRD-05VDC-SL-C-Datasheet.pdf> (vendor PDF mirror; Songle has no stable public URL) |
| Relay module (opto input) | PC817 optocoupler datasheet | Sharp | <https://global.sharp/products/device/lineup/data/pdf/datasheet/pc817xnnsz_e.pdf> |
| SSD1306 OLED | SSD1306 controller datasheet | Solomon Systech | <https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf> (Adafruit mirror of the official document; Solomon Systech distributes via NDA portal) |
| ST-Link V2 | User manual (UM1075) | STMicroelectronics | <https://www.st.com/resource/en/user_manual/um1075-stlinkv2-incircuit-debuggerprogrammer-for-stm8-and-stm32-stmicroelectronics.pdf> |

Notes:

- ST occasionally reshuffles resource URLs; if a link 404s, search the
  document number (e.g. "RM0008") on st.com.
- The sensor v1.2 design notes worth reading: the analog output is the 555's
  RC-filtered square wave whose duty depends on probe capacitance, hence the
  inverse moisture/voltage relationship handled in `moisture.c`. Some v1.2
  batches ship with a wrong-value (1 MΩ) output resistor or a 662K regulator
  that misbehaves below 3.6 V supply — boards that read a constant value can
  usually be fixed by powering from 5 V *through a divider on AOUT* or
  swapping the offending part; well-made units work fine at 3.3 V.
