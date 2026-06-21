# ---------------------------------------------------------------------------
# Smart irrigation firmware -- bare-metal Makefile (arm-none-eabi-gcc)
#
#   make cmsis    fetch the CMSIS headers (one-time, shallow git clones)
#   make          build build/irrigation.elf / .bin / .hex
#   make flash    program via ST-Link using st-flash (stlink tools)
#   make flash-ocd  program via OpenOCD
#   make clean
#
# The alternative PlatformIO build (platformio.ini) shares the same sources
# but uses its own startup file and linker script; this Makefile uses
# src/startup_stm32f103.c and stm32f103c8.ld.
# ---------------------------------------------------------------------------

TARGET  := irrigation
BUILD   := build

PREFIX  := arm-none-eabi-
CC      := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
SIZE    := $(PREFIX)size

# --- CMSIS ------------------------------------------------------------------
# Vendor headers are fetched, not vendored: keeps the repo small and the
# provenance obvious. Pinned to ST's official GitHub mirrors.
CMSIS_DEVICE := lib/cmsis_device_f1
CMSIS_CORE   := lib/cmsis_core

INCLUDES := -Iinclude \
            -I$(CMSIS_DEVICE)/Include \
            -I$(CMSIS_CORE)/CMSIS/Core/Include \
            -I$(CMSIS_CORE)/Include

# --- Flags ------------------------------------------------------------------
# -Os          : flash is 64 KB; size-optimized code also tends to be fast
#                enough at 72 MHz for a 2 Hz control loop.
# -g3          : full debug info costs nothing in the .bin (stripped by
#                objcopy) and makes openocd/gdb sessions pleasant.
# -ffunction/-fdata-sections + --gc-sections : drop unused code per-symbol.
# STM32F103xB  : selects the medium-density device header in stm32f1xx.h
#                (covers C8 and CB -- same die, different flash size).
CPUFLAGS := -mcpu=cortex-m3 -mthumb
CFLAGS   := $(CPUFLAGS) -std=c11 -Os -g3 \
            -Wall -Wextra -Wshadow -Wundef -Wconversion \
            -ffunction-sections -fdata-sections \
            -DSTM32F103xB $(INCLUDES)
LDFLAGS  := $(CPUFLAGS) -T stm32f103c8.ld -nostartfiles \
            --specs=nano.specs \
            -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map

SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:src/%.c=$(BUILD)/%.o)

# --- Rules ------------------------------------------------------------------
.PHONY: all clean flash flash-ocd cmsis size

all: $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).hex size

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS) stm32f103c8.ld
	$(CC) $(OBJS) $(LDFLAGS) -o $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD):
	mkdir -p $(BUILD)

size: $(BUILD)/$(TARGET).elf
	$(SIZE) $<

# Main flash starts at 0x0800_0000 on every STM32.
flash: $(BUILD)/$(TARGET).bin
	st-flash --reset write $< 0x08000000

flash-ocd: $(BUILD)/$(TARGET).elf
	openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
	        -c "program $< verify reset exit"

cmsis:
	@test -d $(CMSIS_DEVICE) || \
	  git clone --depth 1 https://github.com/STMicroelectronics/cmsis_device_f1 $(CMSIS_DEVICE)
	@test -d $(CMSIS_CORE) || \
	  git clone --depth 1 https://github.com/STMicroelectronics/cmsis_core $(CMSIS_CORE)

clean:
	rm -rf $(BUILD)
