
# =====================================================
# 1. Project configuration
# =====================================================

.DEFAULT_GOAL := all

TOP ?= top

VERILATOR ?= verilator

VSRCDIR := vsrc
CSRCDIR := csrc
BUILD_DIR := build


# =====================================================
# 2. Verilator flags
# =====================================================

VERILATOR_FLAGS ?= -Wall
VERILATOR_FLAGS += --trace-vcd --timescale 1ns/1ps
VERILATOR_FLAGS += \
	-Wno-DECLFILENAME \
	-Wno-UNUSEDSIGNAL
# Verilog include search paths
VERILATOR_FLAGS += -I$(abspath $(VSRCDIR))


# =====================================================
# 3. Automatically find source files
# =====================================================

# Verilog source files
VSRCS := $(shell find $(VSRCDIR) -type f \
	\( -name '*.v' -o -name '*.sv' -o -name '*.vh' \) | sort)

# All C/C++ source files
CSRCS := $(shell find $(CSRCDIR) -type f \
	\( -name '*.c' -o -name '*.cc' -o -name '*.cpp' \) | sort)

# C++ entry points
SIM_CSRCS := $(filter-out $(CSRCDIR)/nvboard_main.cpp, $(CSRCS))

NVBOARD_MAIN := $(CSRCDIR)/nvboard_main.cpp
NVBOARD_CSRCS := $(abspath $(NVBOARD_MAIN))


# =====================================================
# 4. Simulation build directories and executables
# =====================================================

# Command-line simulation
SIM_OBJ_DIR := $(BUILD_DIR)/sim_obj
SIM_BIN := $(BUILD_DIR)/V$(TOP)

# NVBoard simulation
NVBOARD_OBJ_DIR := $(BUILD_DIR)/nvboard_obj
NVBOARD_BIN := $(BUILD_DIR)/nvboard


# =====================================================
# 5. NVBoard configuration
# =====================================================

NVBOARD_HOME ?= /home/owenbao/ysyx-workbench/nvboard

NXDC_FILES := constr/top.nxdc

SRC_AUTO_BIND := $(abspath $(BUILD_DIR)/auto_bind.cpp)


# =====================================================
# 6. Include NVBoard build rules
# =====================================================

include $(NVBOARD_HOME)/scripts/nvboard.mk

# nvboard.mk adds NVBOARD_USR_INC to INC_PATH
INCFLAGS := $(addprefix -I, $(INC_PATH))

# Define the Verilator top-module C++ class name
CXXFLAGS += $(INCFLAGS) -DTOP_NAME="\"V$(TOP)\""


# =====================================================
# 7. Generate automatic pin binding source
# =====================================================

$(SRC_AUTO_BIND): $(NXDC_FILES)
	@mkdir -p $(dir $@)
	python3 $(NVBOARD_HOME)/scripts/auto_pin_bind.py $< $@


# =====================================================
# 8. Default target
# =====================================================

.PHONY: all

all: sim


# =====================================================
# 9. Help
# =====================================================

.PHONY: help

help:
	@echo "NPC Verilator Commands:"
	@echo ""
	@echo "  make lint          - Check RTL code"
	@echo "  make compile       - Build command-line simulation"
	@echo "  make sim           - Run command-line simulation"
	@echo ""
	@echo "  make nvboard       - Build NVBoard simulation"
	@echo "  make run-nvboard   - Build and run NVBoard"
	@echo ""
	@echo "  make clean         - Remove local build files"
	@echo "  make check         - Check project source files"
	@echo "  make help          - Show this help"
	@echo ""
	@echo "Top module: $(TOP)"
	@echo "Verilog sources: $(VSRCS)"
	@echo "C++ sources: $(CSRCS)"


# =====================================================
# 10. Check source files
# =====================================================

.PHONY: check

check:
	@test -n "$(VSRCS)" || \
		{ echo "ERROR: No Verilog files found in $(VSRCDIR)"; exit 1; }

	@test -f "$(CSRCDIR)/main.cpp" || \
		{ echo "ERROR: $(CSRCDIR)/main.cpp not found"; exit 1; }

	@test -n "$(SIM_CSRCS)" || \
		{ echo "ERROR: No C++ simulation source found"; exit 1; }


# =====================================================
# 11. RTL static checking
# =====================================================

.PHONY: lint

lint: check
	$(VERILATOR) --lint-only $(VERILATOR_FLAGS) \
		--top-module $(TOP) \
		$(VSRCS)


# =====================================================
# 12. Build command-line simulation
# =====================================================

$(SIM_BIN): $(VSRCS) $(SIM_CSRCS) Makefile ../Makefile
	@mkdir -p $(SIM_OBJ_DIR)

	$(VERILATOR) --cc --exe --build $(VERILATOR_FLAGS) \
		--top-module $(TOP) \
		--Mdir $(SIM_OBJ_DIR) \
		-o $(abspath $(SIM_BIN)) \
		$(VSRCS) $(SIM_CSRCS)


# Compile target
.PHONY: compile

compile: check $(SIM_BIN)


# =====================================================
# 13. Run command-line simulation
# =====================================================

.PHONY: sim

sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	$(MAKE) lint
	$(MAKE) compile
	./$(SIM_BIN)


# =====================================================
# 14. Check NVBoard files
# =====================================================

.PHONY: check-nvboard

check-nvboard:
	@test -f "$(NVBOARD_MAIN)" || \
		{ echo "ERROR: $(NVBOARD_MAIN) not found"; exit 1; }

	@test -f "$(NXDC_FILES)" || \
		{ echo "ERROR: $(NXDC_FILES) not found"; exit 1; }

	@test -f "$(NVBOARD_HOME)/scripts/nvboard.mk" || \
		{ echo "ERROR: NVBoard installation not found"; exit 1; }


# =====================================================
# 15. Build NVBoard simulation
# =====================================================

$(NVBOARD_BIN): $(VSRCS) $(NVBOARD_CSRCS) \
	$(SRC_AUTO_BIND) $(NVBOARD_ARCHIVE) Makefile ../Makefile

	
	@rm -rf $(NVBOARD_OBJ_DIR)
	@mkdir -p $(NVBOARD_OBJ_DIR)

	$(VERILATOR) -MMD --build -cc $(VERILATOR_FLAGS) -Wno-fatal\
		--top-module $(TOP) \
		$(VSRCS) $(NVBOARD_CSRCS) \
		$(SRC_AUTO_BIND) $(NVBOARD_ARCHIVE) \
		$(addprefix -CFLAGS , $(CXXFLAGS)) \
		$(addprefix -LDFLAGS , $(LDFLAGS)) \
		--Mdir $(NVBOARD_OBJ_DIR) \
		--exe -o $(abspath $(NVBOARD_BIN))


# Build only
.PHONY: nvboard

nvboard: check-nvboard
	$(MAKE) $(NVBOARD_BIN)


# =====================================================
# 16. Run NVBoard
# =====================================================

.PHONY: run-nvboard

run-nvboard: nvboard
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@$(NVBOARD_BIN)


# =====================================================
# 17. Clean
# =====================================================

.PHONY: clean

clean:
	rm -rf $(BUILD_DIR)

# =====================================================
# 18. Include parent Makefile
# =====================================================

include ../Makefile
