# 1. Project configuration
.DEFAULT_GOAL := all

TOP ?= top

VERILATOR ?= verilator

VSRCDIR := vsrc
CSRCDIR := csrc
BUILD_DIR := build

# 2. Verilator flags
VERILATOR_FLAGS ?= -Wall
VERILATOR_FLAGS += --trace-vcd --timescale 1ns/1ps

# 3. Automatically find source files
VSRCS := $(shell find $(VSRCDIR) -type f \( -name '*.v' -o -name '*.sv' \) | sort)

CSRCS := $(shell find $(CSRCDIR) -type f \( -name '*.cpp' -o -name '*.cc' -o -name '*.c' \) | sort)

# 4. Simulation executable address
SIM_BIN := $(BUILD_DIR)/V$(TOP)

#5. Targets
.PHONY: all lint check compile sim clean help

all:
	sim

# Help information
help:
	@echo "NPC Verilator Commands:"
	@echo "  make lint       - Check RTL code"
	@echo "  make compile    - Build simulation executable"
	@echo "  make sim        - Build and run simulation"
	@echo "  make clean      - Remove generated files"
	@echo "  make check      - Check if code exists"
	@echo "Top module: $(TOP)"
	@echo "Verilog sources: $(VSRCS)"
	@echo "C++ sources: $(CSRCS)"

# Check source files
check:
	@test -n "$(VSRCS)" || \
		{ echo "ERROR: No Verilog files found in $(VSRCDIR)"; exit 1; }
	@test -n "$(CSRCS)" || \
		{ echo "ERROR: No C/C++ files found in $(CSRCDIR)"; exit 1; }

# RTL static checking
lint: check
	$(VERILATOR) --lint-only $(VERILATOR_FLAGS) \
		--top-module $(TOP) \
		$(VSRCS)

# Build Verilator model and C++ simulation program
$(SIM_BIN): $(VSRCS) $(CSRCS) Makefile ../Makefile
	@mkdir -p $(BUILD_DIR)
	$(VERILATOR) --cc --exe --build $(VERILATOR_FLAGS) \
		--top-module $(TOP) \
		--Mdir $(BUILD_DIR) \
		$(VSRCS) $(CSRCS)

# Compile target
compile: check $(SIM_BIN)

# Run simulation
sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	$(MAKE) lint
	$(MAKE) compile
	./$(SIM_BIN)

# Clean generated files
clean:
	rm -rf $(BUILD_DIR)

include ../Makefile
