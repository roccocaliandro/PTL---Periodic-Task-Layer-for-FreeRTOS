# The directory that contains FreeRTOS source code
FREERTOS_ROOT := ../FreeRTOS

# The project source code folder
PROJECT_FOLDER := .
UTILS_FOLDER := ./Utils
PTL_FOLDER := ./PTL
TESTS_FOLDER := ./Tests

# FreeRTOS kernel
KERNEL_DIR := $(FREERTOS_ROOT)
KERNEL_PORT_DIR := $(KERNEL_DIR)/portable/GCC/ARM_CM3

# Where to store all the generated files (objects, elf and map)
OUTPUT_DIR := ./Output
DEMO_NAME := Project
ELF := $(OUTPUT_DIR)/$(DEMO_NAME).elf
MAP := $(OUTPUT_DIR)/$(DEMO_NAME).map

# Compiler toolchain
CC := arm-none-eabi-gcc
LD := arm-none-eabi-gcc
SIZE := arm-none-eabi-size

# Target embedded board and CPU
MACHINE := mps2-an385
CPU := cortex-m3

# Use -s to connect to gdb port 1234 and -S to wait before executing
QEMU_FLAGS_DBG = -s -S

INCLUDE_DIRS = -I$(KERNEL_DIR)/include -I$(KERNEL_PORT_DIR)
INCLUDE_DIRS += -I$(PROJECT_FOLDER)
INCLUDE_DIRS += -I$(UTILS_FOLDER)
INCLUDE_DIRS += -I$(PTL_FOLDER)/include    # ← DECOMMENTARE

VPATH += $(KERNEL_DIR) $(KERNEL_PORT_DIR) $(KERNEL_DIR)/portable/MemMang
VPATH += $(PROJECT_FOLDER)
VPATH += $(UTILS_FOLDER)
VPATH += $(PTL_FOLDER)/source              
VPATH += $(TESTS_FOLDER)                   

# Include paths. See INCLUDE_DIRS
CFLAGS = $(INCLUDE_DIRS)

# Don't include standard libraries
CFLAGS += -ffreestanding

# Target ARM cortex M3 processor
CFLAGS += -mcpu=$(CPU)

# Use the thumb 16 bits instruction set. Required for cortex-M
CFLAGS += -mthumb

# Print all the most common warnings
CFLAGS += -Wall

# Print extra warnings, not included in -Wall
CFLAGS += -Wextra

# Print warnings about variable shadowing
CFLAGS += -Wshadow

# Include debug information (-g) with maximum level of detail (3)
CFLAGS += -g3

# Optimize (-O) the size (s) of the generated executable
CFLAGS += -Os

# Place each function in a dedicated section
CFLAGS += -ffunction-sections

# Place each variable in a dedicated section
CFLAGS += -fdata-sections

# Specify the linker script
LDFLAGS = -T ./mps2_m3.ld

# Don't use the standard start-up files
LDFLAGS += -nostartfiles

# Optimize compilation to reduce memory
LDFLAGS += -specs=nano.specs

# Optimize compilation targeting a system without any operating system
LDFLAGS += -specs=nosys.specs

# Generate map file with memory layout
LDFLAGS += -Xlinker -Map=$(MAP)

# Remove unused sections
LDFLAGS += -Xlinker --gc-sections

# Link specifically for cortex M3 and thumb instruction set
LDFLAGS += -mcpu=$(CPU) -mthumb

# Kernel files
SOURCE_FILES += $(KERNEL_DIR)/list.c
SOURCE_FILES += $(KERNEL_DIR)/tasks.c
SOURCE_FILES += $(KERNEL_DIR)/queue.c
SOURCE_FILES += $(KERNEL_DIR)/portable/MemMang/heap_4.c
SOURCE_FILES += $(KERNEL_DIR)/portable/GCC/ARM_CM3/port.c

ENTRY_POINT ?= $(PROJECT_FOLDER)/main.c

# Project files
SOURCE_FILES += $(ENTRY_POINT)
SOURCE_FILES += $(UTILS_FOLDER)/uart.c

# PTL files (← AGGIUNGERE QUESTE LINEE)
SOURCE_FILES += $(PTL_FOLDER)/source/ptl_trace.c
SOURCE_FILES += $(PTL_FOLDER)/source/ptl_wrapper.c
SOURCE_FILES += $(PTL_FOLDER)/source/ptl_scheduler.c


# Start-up code
SOURCE_FILES += ./startup.c

# Create list of object files
OBJS = $(SOURCE_FILES:%.c=%.o)

# Remove path from object filename
OBJS_NOPATH = $(notdir $(OBJS))

# Prepend output dir to object filenames
OBJS_OUTPUT = $(OBJS_NOPATH:%.o=$(OUTPUT_DIR)/%.o)

all: $(ELF)

$(ELF): $(OBJS_OUTPUT) ./mps2_m3.ld Makefile
	@echo "\n\n--- Final linking ---\n"
	$(LD) $(LDFLAGS) $(OBJS_OUTPUT) -o $(ELF)
	$(SIZE) $(ELF)

$(OUTPUT_DIR)/%.o : %.c Makefile $(OUTPUT_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUTPUT_DIR):
	mkdir -p $(OUTPUT_DIR)

cleanobj:
	rm -f $(OUTPUT_DIR)/*.o

clean:
	rm -rf $(ELF) $(MAP) $(OUTPUT_DIR)/*.o $(OUTPUT_DIR)

qemu_start:
	qemu-system-arm -machine $(MACHINE) -cpu $(CPU) -kernel \
		$(ELF) -monitor none -nographic -serial stdio

qemu_debug:
	qemu-system-arm -machine $(MACHINE) -cpu $(CPU) -kernel \
		$(ELF) -monitor none -nographic -serial stdio $(QEMU_FLAGS_DBG)

gdb_start:
	arm-none-eabi-gdb -ex "target remote localhost:1234" $(ELF)

#   "run_single_test" - MacOS/Linux Compatible
#    Starts QEMU in background, sleeps 5s, kills it, then checks logs.
run_single_test: cleanobj $(ELF)
	@echo "   -> Compiling..."
	@echo "   -> Running QEMU (Duration: 5s)..."
	@# Run QEMU in background, save PID, sleep, then kill it
	@qemu-system-arm -machine $(MACHINE) -cpu $(CPU) \
		-kernel $(ELF) -monitor none -nographic -serial stdio \
		> qemu_test.log 2>&1 & \
		PID=$$!; \
		sleep 5; \
		kill $$PID > /dev/null 2>&1 || true
	@# Check the log for the magic word
	@if grep -q "\[PASS\]" qemu_test.log; then \
		echo "   -> RESULT: PASSED ✅"; \
	else \
		echo "   -> RESULT: FAILED ❌"; \
		echo "   -> DEBUG OUTPUT (First 20 lines):"; \
		head -n 20 qemu_test.log; \
		exit 1; \
	fi

# Gather all test files in Tests/ folder
TEST_FILES := $(wildcard $(TESTS_FOLDER)/*.c)

.PHONY: tests

#   "make tests" - The Master Command
#    Loops through every file found in Tests/ and runs it.
tests:
	@echo "\n========================================"
	@echo "   STARTING AUTOMATED REGRESSION SUITE   "
	@echo "========================================"
	@for test in $(TEST_FILES); do \
		echo "\n----------------------------------------"; \
		echo "[TESTING] $$test"; \
		echo "----------------------------------------"; \
		$(MAKE) run_single_test ENTRY_POINT=$$test || exit 1; \
	done
	@echo "\n========================================"
	@echo "   ✅ ALL TESTS PASSED SUCCESSFULLY      "
	@echo "========================================"


# ----PYTHON FRAMEWORK -----
.PHONY: generate_config
generate_config:
	@python3 ./Tools/framework.py