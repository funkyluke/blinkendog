# Blinkendog firmware (PY32C682, Cortex-M0+)
#
#   make                      build build/blinkendog.{elf,hex,bin}
#   make TOUCH_DEBUG=1        bring-up build: eyes show the touch signal, never sleeps
#   make DEBUG_IN_STOP=1      keep SWD alive in Stop (more current)
#   make BRIGHTNESS=160       cap the LED brightness (0..255)
#   make clean
#
# Needs the Arm GNU toolchain (arm-none-eabi-gcc) on PATH, or set
# TOOLCHAIN=/path/to/bin/arm-none-eabi-

TOOLCHAIN ?= arm-none-eabi-
CC      := $(TOOLCHAIN)gcc
OBJCOPY := $(TOOLCHAIN)objcopy
SIZE    := $(TOOLCHAIN)size

BUILD := build
NAME  := blinkendog
SRCS  := $(wildcard src/*.c)
OBJS  := $(patsubst src/%.c,$(BUILD)/%.o,$(SRCS))

DEFS :=
ifdef TOUCH_DEBUG
DEFS += -DTOUCH_DEBUG=$(TOUCH_DEBUG)
endif
ifdef DEBUG_IN_STOP
DEFS += -DDEBUG_IN_STOP=$(DEBUG_IN_STOP)
endif
ifdef BRIGHTNESS
DEFS += -DBRIGHTNESS=$(BRIGHTNESS)
endif
ifdef TOUCH_THR_DIV
DEFS += -DTOUCH_THR_DIV=$(TOUCH_THR_DIV)
endif

# Rebuild everything when the options above change. build/flags holds the
# last DEFS; a change forces every step (timestamps alone miss a switch made
# within the same second, and an empty rewrite keeps the old mtime on Windows).
FLAGS     := $(BUILD)/flags
FLAGS_TXT := defs: $(strip $(DEFS))
REBUILD   :=
ifneq ($(file <$(FLAGS)),$(FLAGS_TXT))
REBUILD   := force
ifneq ($(wildcard $(BUILD)),)
$(file >$(FLAGS),$(FLAGS_TXT))
endif
endif

CFLAGS := -mcpu=cortex-m0plus -mthumb -Os -g3 -std=c11 \
          -Wall -Wextra -Wno-unused-parameter \
          -ffunction-sections -fdata-sections -ffreestanding \
          -Isrc -Ivendor/cmsis -Ivendor/puya $(DEFS)
LDFLAGS := -mcpu=cortex-m0plus -mthumb -nostartfiles -nostdlib \
           -Tpy32c682.ld -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(NAME).map \
           -Wl,--print-memory-usage

all: $(BUILD)/$(NAME).hex $(BUILD)/$(NAME).bin

$(BUILD)/%.o: src/%.c src/*.h Makefile $(REBUILD) | $(FLAGS)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(NAME).elf: $(OBJS) py32c682.ld $(REBUILD)
	$(CC) $(LDFLAGS) $(OBJS) -lgcc -o $@
	$(SIZE) $@

$(BUILD)/$(NAME).hex: $(BUILD)/$(NAME).elf $(REBUILD)
	$(OBJCOPY) -O ihex $< $@

$(BUILD)/$(NAME).bin: $(BUILD)/$(NAME).elf $(REBUILD)
	$(OBJCOPY) -O binary $< $@

$(BUILD):
	mkdir -p $(BUILD)

$(FLAGS): | $(BUILD)
	$(file >$@,$(FLAGS_TXT))

force:

clean:
	rm -rf $(BUILD)

.PHONY: all clean force
