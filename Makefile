# Compiler
CC = arm-none-eabi-gcc


# Select board (override via: make BOARD=<board-name>)
BOARD ?= stm32f407vg-disc1
include boards/$(BOARD)/board.mk


# Optimization level (override via: make OPT=-O2 or make OPT=-Os)
# Default -O0 for step-by-step debugging; test with -O2/-Os to verify volatile & timing correctness
OPT ?= -O0


# Build output paths (unified lowercase directory for cross-platform Linux/macOS/Windows support)
BUILD_DIR = build/$(BOARD)
OBJ_DIR   = $(BUILD_DIR)/obj
ELF_FILE  = $(BUILD_DIR)/firmware.elf
MAP_FILE  = $(BUILD_DIR)/firmware.map


# Compiler Flags
# -MMD -MP: Auto-generate .d header dependency files alongside each .o file so editing
#           any .h header automatically triggers incremental rebuilds of dependent .c files.
#           (-MP adds phony targets for headers so removing/renaming a header won't break make.)
CFLAGS = \
    -mthumb \
    -mfloat-abi=soft \
    -std=gnu11 \
    $(OPT) \
    -Wall \
    -Wextra \
    -Wshadow \
    -Wundef \
    -g3 \
    -ffunction-sections \
    -fdata-sections \
    -ffreestanding \
    -MMD \
    -MP

CFLAGS += $(CPU_FLAGS)
CFLAGS += -Idrivers/$(MCU_FAMILY)/cpu/inc
CFLAGS += -Idrivers/$(MCU_FAMILY)/mcu/inc
CFLAGS += -Ilibc/inc
CFLAGS += -Iplatform/debug/inc
CFLAGS += -Ibsp/inc
CFLAGS += -Iapp/inc


# Linker Flags
# -specs=nano.specs & -u _printf_float: Must be passed at link stage to link newlib-nano
#                                       with floating-point printf support.
# -Wl,-Map=$(MAP_FILE): Uses consistent lowercase build/ path (avoids failure on Linux/macOS).
LDFLAGS = \
    -mthumb \
    -mfloat-abi=soft \
    -specs=nosys.specs \
    -specs=nano.specs \
    -u _printf_float \
    -Wl,--gc-sections \
    -Wl,-Map=$(MAP_FILE) \
    -Wl,--print-memory-usage
#   -Wl,--print-gc-sections

LDFLAGS += $(CPU_FLAGS)
LDFLAGS += -T $(LINKER_SCRIPT)


.PHONY: \
    all \
    clean \
    flash-code \
    openocd \
    gdb \
    elf-sections \
    print-obj


# .c source files
SRC = \
    $(wildcard core/src/*.c) \
    $(STARTUP_FILE) \
    $(wildcard drivers/$(MCU_FAMILY)/cpu/src/*.c) \
    $(wildcard drivers/$(MCU_FAMILY)/mcu/src/*.c) \
    $(wildcard libc/src/*.c) \
    $(wildcard platform/debug/src/*.c) \
	$(wildcard bsp/src/*.c) \
    $(wildcard app/src/*.c)


# .o object files and .d header dependency files
OBJ = $(patsubst %.c, $(OBJ_DIR)/%.o, $(SRC))
DEP = $(OBJ:.o=.d)


# Build final ELF firmware binary
all: $(ELF_FILE)


# Compile each .c source file into .o object file (and emit .d dependency file via -MMD -MP)
$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@


# Link all object files into final ELF executable file
$(ELF_FILE): $(OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ -o $@


# Remove all generated build artifacts for selected board
clean:
	rm -rf $(BUILD_DIR)/*


# Flash firmware to target MCU using OpenOCD
# Trailing '\' joins -f and -c into a single openocd invocation
flash-code:
	openocd \
		-f $(OPENOCD_FILE) \
		-c "program $(ELF_FILE) verify reset exit"


# Start OpenOCD GDB server for debugging
openocd:
	openocd -f $(OPENOCD_FILE)


# Launch ARM GDB debugger with current ELF file
gdb:
	arm-none-eabi-gdb $(ELF_FILE)


# Display ELF memory sections and sizes
elf-sections:
	arm-none-eabi-objdump -h $(ELF_FILE)


# Print all generated object file paths
print-obj:
	@echo $(OBJ)


# Include auto-generated header dependency rules (silently ignored on first clean build)
-include $(DEP)