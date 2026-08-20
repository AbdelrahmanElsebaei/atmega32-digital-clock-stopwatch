# ATmega32 digital clock / stopwatch - build rules
#
#   make          build build/stopwatch.elf and build/stopwatch.hex
#   make size     report flash and RAM usage
#   make lss      generate an annotated disassembly listing
#   make flash    program the device with avrdude
#   make clean    remove build artefacts
#
# Override on the command line, e.g.  make MCU=atmega16 F_CPU=8000000UL

MCU        ?= atmega32
F_CPU      ?= 16000000UL
PROGRAMMER ?= usbasp
PORT       ?= usb

CC      := avr-gcc
OBJCOPY := avr-objcopy
OBJDUMP := avr-objdump
SIZE    := avr-size

WARNINGS := -Wall -Wextra -Wpedantic -Wshadow -Wundef -Wstrict-prototypes
CFLAGS   := -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=gnu99 -Os $(WARNINGS) \
            -ffunction-sections -fdata-sections
CPPFLAGS := -Iinclude
LDFLAGS  := -mmcu=$(MCU) -Wl,--gc-sections

BUILD_DIR := build
TARGET    := $(BUILD_DIR)/stopwatch
SOURCES   := $(wildcard src/*.c)
OBJECTS   := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SOURCES))
DEPS      := $(OBJECTS:.o=.d)

.PHONY: all size lss flash clean

all: $(TARGET).hex size

$(TARGET).elf: $(OBJECTS) | $(BUILD_DIR)
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

size: $(TARGET).elf
	@$(SIZE) --mcu=$(MCU) --format=avr $<

lss: $(TARGET).elf
	$(OBJDUMP) -h -S $< > $(TARGET).lss

flash: $(TARGET).hex
	avrdude -c $(PROGRAMMER) -p $(MCU) -P $(PORT) -U flash:w:$<:i

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)
