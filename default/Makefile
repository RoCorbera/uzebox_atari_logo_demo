###############################################################################
# atari_logo
# Same layout as a stock Uzebox game: make builds the ELF, HEX, listing and UZE.
###############################################################################

PROJECT = atari_logo
GAME = atari_logo
MCU = atmega644
TARGET = $(GAME).elf
CC = avr-gcc
INFO = ../gameinfo.properties

## Path to the Uzebox kernel/ directory (override via env or `make KERNEL_DIR=...`).
KERNEL_DIR ?= ../../../kernel
## Self-contained video mode bundled inside this repository.
VIDEO_MODE_DIR = $(abspath ../video_mode_160x192)

## Directory containing packrom, with a trailing slash (empty = use packrom from PATH).
UZEBIN_DIR ?=

KERNEL_OPTIONS = -DVIDEO_MODE=0 -DVIDEO_MODE_PATH="$(VIDEO_MODE_DIR)" -DINTRO_LOGO=0 -DSOUND_MIXER=0

COMMON = -mmcu=$(MCU)

CFLAGS = $(COMMON)
CFLAGS += -Wall -gdwarf-2 -std=gnu99 -DF_CPU=28636360UL -Os -fsigned-char -ffunction-sections -fno-toplevel-reorder
CFLAGS += -MD -MP -MT $(*F).o -MF dep/$(@F).d
CFLAGS += $(KERNEL_OPTIONS)

ASMFLAGS = $(COMMON)
ASMFLAGS += $(CFLAGS)
ASMFLAGS += -x assembler-with-cpp -Wa,-gdwarf2

LDFLAGS = $(COMMON)
LDFLAGS += -Wl,-Map=$(GAME).map
LDFLAGS += -Wl,-gc-sections

HEX_FLASH_FLAGS = -R .eeprom
HEX_EEPROM_FLAGS = -j .eeprom
HEX_EEPROM_FLAGS += --set-section-flags=.eeprom="alloc,load"
HEX_EEPROM_FLAGS += --change-section-lma .eeprom=0 --no-change-warnings

OBJECTS = uzeboxVideoEngineCore.o uzeboxCore.o uzeboxSoundEngine.o uzeboxSoundEngineCore.o uzeboxVideoEngine.o spiram.o $(GAME).o

INCLUDES = -I"$(KERNEL_DIR)" -I"$(VIDEO_MODE_DIR)"

## CMD.exe is the recipe shell when make is started from a plain command prompt.
ifeq ($(OS),Windows_NT)
SHELL = cmd.exe
.SHELLFLAGS = /c
endif

all: $(TARGET) $(GAME).hex $(GAME).lss $(GAME).uze size

uzeboxVideoEngineCore.o: $(KERNEL_DIR)/uzeboxVideoEngineCore.s $(VIDEO_MODE_DIR)/scanout.s
	$(CC) $(INCLUDES) $(ASMFLAGS) -c $<

uzeboxSoundEngineCore.o: $(KERNEL_DIR)/uzeboxSoundEngineCore.s
	$(CC) $(INCLUDES) $(ASMFLAGS) -c $<

uzeboxCore.o: $(KERNEL_DIR)/uzeboxCore.c
	$(CC) $(INCLUDES) $(CFLAGS) -c $<

uzeboxSoundEngine.o: $(KERNEL_DIR)/uzeboxSoundEngine.c
	$(CC) $(INCLUDES) $(CFLAGS) -c $<

uzeboxVideoEngine.o: $(KERNEL_DIR)/uzeboxVideoEngine.c $(VIDEO_MODE_DIR)/videoMode.c $(VIDEO_MODE_DIR)/videoMode.h
	$(CC) $(INCLUDES) $(CFLAGS) -c $<

spiram.o: $(KERNEL_DIR)/spiram.s
	$(CC) $(INCLUDES) $(ASMFLAGS) -c $<

$(GAME).o: ../$(GAME).c
	$(CC) $(INCLUDES) $(CFLAGS) -c $<

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) $(OBJECTS) -o $(TARGET)

%.hex: $(TARGET)
	avr-objcopy -O ihex $(HEX_FLASH_FLAGS) $< $@

%.lss: $(TARGET)
	avr-objdump -h -S $< > $@

## packrom reads gameinfo.properties and writes the .uze the emulator loads.
%.uze: $(GAME).hex $(INFO)
	$(UZEBIN_DIR)packrom $(GAME).hex $(GAME).uze $(INFO)

size: $(TARGET)
	avr-size -C --mcu=$(MCU) $(TARGET)

.PHONY: clean
clean:
ifeq ($(OS),Windows_NT)
	-del /q $(OBJECTS) $(GAME).elf $(GAME).hex $(GAME).uze $(GAME).lss $(GAME).map 2>nul
	-if exist dep rmdir /s /q dep
else
	-rm -rf $(OBJECTS) $(GAME).elf $(GAME).hex $(GAME).uze $(GAME).lss $(GAME).map dep
endif

ifeq ($(OS),Windows_NT)
$(shell if not exist dep mkdir dep)
else
$(shell mkdir -p dep)
endif

-include $(wildcard dep/*)
