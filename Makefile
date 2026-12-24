# ==============================================================================
# SmartFusion2 SDK Top-Level Makefile (Linux / macOS / Windows Git Bash & WSL)
# ==============================================================================
BOARD  ?= m2s025_creative
APP    ?= 09_lvgl_widgets_demo
MEM    ?= esram
TYPE   ?= MinSizeRel
#TYPE    =Debug
#TYPE=RelWithDebInfo

PORT   ?= 3333
FRESH  ?= 0

# Display / Touch backend selection (ili9488 + maxtouch for AC320007, or hx8347d + xpt2046 for Waveshare)
DISPLAY_DRV ?= ili9488
TOUCH_DRV   ?= maxtouch

# Optional FPGA / Libero flow variables (use '=' so $(BOARD_DIR) expands after board normalization)
FPGA_DESIGN ?= maxtouch_ac320007
FPGA_CLEAN  ?= 0
FPGA_DIR     = bsp/$(BOARD_DIR)/fpga


# Normalize board aliases into (BOARD_DIR, PREFIX, OPENOCD_DEV)
BOARD_NORM := $(subst -,_,$(BOARD))
ifeq ($(BOARD_NORM),m2s025_creative)
  BOARD_DIR   := m2s025_creative
  PREFIX      := m2s025
  OPENOCD_DEV := M2S025
else ifeq ($(BOARD_NORM),m2s025)
  BOARD_DIR   := m2s025_creative
  PREFIX      := m2s025
  OPENOCD_DEV := M2S025
else ifeq ($(BOARD_NORM),m2s010_maker)
  BOARD_DIR   := m2s010_maker
  PREFIX      := m2s010
  OPENOCD_DEV := M2S010
else ifeq ($(BOARD_NORM),m2s010)
  BOARD_DIR   := m2s010_maker
  PREFIX      := m2s010
  OPENOCD_DEV := M2S010
else ifeq ($(BOARD_NORM),m2s090_eval)
  BOARD_DIR   := m2s090_eval
  PREFIX      := m2s090
  OPENOCD_DEV := M2S090
else ifeq ($(BOARD_NORM),m2s090)
  BOARD_DIR   := m2s090_eval
  PREFIX      := m2s090
  OPENOCD_DEV := M2S090
else
  $(error Unsupported BOARD=$(BOARD). Use m2s025_creative, m2s010_maker, or m2s090_eval)
endif

PRESET     := $(PREFIX)-$(MEM)
BUILD_DIR  := build/$(PRESET)
GDB_SCRIPT := $(BUILD_DIR)/sf2_$(MEM).gdb
FRESH_FLAG := $(if $(filter 1,$(FRESH)),--fresh,)

# Cross-platform tool resolution (override TOOLCHAIN_BIN / OPENOCD_BIN / GDB_BIN as needed)
UNAME_S := $(shell uname -s 2>/dev/null || echo Windows)
ifneq ($(findstring MINGW,$(UNAME_S))$(findstring MSYS,$(UNAME_S))$(findstring Windows,$(UNAME_S)),)
  EXT           := .exe
  TOOLCHAIN_BIN ?= C:/Microchip/SoftConsole-v2021.1/arm-none-eabi-gcc/bin
  OPENOCD_BIN   ?= C:/Microchip/SoftConsole-v2021.1/openocd/bin/openocd$(EXT)
else
  EXT           :=
  TOOLCHAIN_BIN ?=
  OPENOCD_BIN   ?= openocd
endif

GDB_BIN ?= $(if $(TOOLCHAIN_BIN),$(TOOLCHAIN_BIN)/arm-none-eabi-gdb$(EXT),arm-none-eabi-gdb)

# Resolve built artifacts dynamically so any example target path works
find_artifact = $(firstword $(wildcard $(BUILD_DIR)/examples/$(1)/$(1).$(2) $(BUILD_DIR)/$(1)/$(1).$(2)) $(shell find "$(BUILD_DIR)" -name "$(1).$(2)" 2>/dev/null | head -n 1))

.PHONY: help list-apps configure build openocd gdb debug-ram flash clean distclean \
        fpga-help fpga-create fpga-synthesis fpga-pnr fpga-timing fpga-bitfile fpga-program fpga-all \
        fpga-clean-project fpga-clean-build

help:
	@echo "SmartFusion2 SDK Makefile"
	@echo ""
	@echo "Variables:"
	@echo "  BOARD=m2s025_creative      Board (also accepts m2s025-creative, m2s025, m2s010_maker, m2s090_eval)"
	@echo "  APP=09_lvgl_widgets_demo   Target app name (any example under examples/)"
	@echo "  MEM=esram|envm             Memory target (default: esram)"
	@echo "  TYPE=MinSizeRel            CMake build type (MinSizeRel, Debug, RelWithDebInfo)"
	@echo "  PORT=3333                  OpenOCD GDB TCP port"
	@echo "  FRESH=1                    Pass --fresh to CMake configure"
	@echo "  FPGA_DESIGN=waveshare_lcd  Libero design manifest under bsp/<board>/fpga/scripts/designs/"
	@echo "  FPGA_CLEAN=0|1             Pass CLEAN to create_design.tcl"
	@echo ""
	@echo "Firmware Targets:"
	@echo "  list-apps                  List available example directories under examples/"
	@echo "  configure                  Configure CMake preset ($(PRESET)) with BOARD=$(BOARD_DIR) & DEBUG_APP=$(APP)"
	@echo "  build                      Configure and build $(APP) in $(BUILD_DIR)"
	@echo "  openocd                    Start OpenOCD GDB server on port $(PORT) for $(OPENOCD_DEV)"
	@echo "  gdb                        Build $(APP) and launch arm-none-eabi-gdb directly with $(GDB_SCRIPT)"
	@echo "  flash                      Build $(APP) with MEM=envm and program/verify eNVM (0x60000000)"
	@echo "  clean                      Clean artifacts in $(BUILD_DIR)"
	@echo "  distclean                  Remove build/ directory"
	@echo ""
	@echo "FPGA Targets (delegates to $(FPGA_DIR)/Makefile):"
	@echo "  fpga-help                  Show FPGA Makefile help"
	@echo "  fpga-create                Create or open FPGA project"
	@echo "  fpga-synthesis             Run SYNTHESIZE"
	@echo "  fpga-pnr                   Run SYNTHESIZE + PLACEROUTE"
	@echo "  fpga-timing                Run SYNTHESIZE + PLACEROUTE + VERIFYTIMING"
	@echo "  fpga-bitfile               Run through programming data/file generation"
	@echo "  fpga-program               Run SYNTHESIZE + PLACEROUTE + PROGRAMDEVICE"
	@echo "  fpga-all                   Run full flow through PROGRAMDEVICE"
	@echo "  fpga-clean-project         Remove only $(FPGA_DESIGN) project folder"
	@echo "  fpga-clean-build           Remove FPGA build directory"

list-apps:
	@find examples -mindepth 1 -maxdepth 1 -type d -exec basename {} \; | sort

configure:
	@test -d "examples/$(APP)" || { echo "ERROR: Unknown APP=$(APP). Run 'make list-apps'."; exit 1; }
	cmake --preset $(PRESET) $(FRESH_FLAG) \
		-DBOARD=$(BOARD_DIR) \
		-DCMAKE_BUILD_TYPE=$(TYPE) \
		-DDEBUG_APP=$(APP) \
		-DSF2_DISPLAY_BACKEND=$(DISPLAY_DRV) \
		-DSF2_TOUCH_BACKEND=$(TOUCH_DRV)

flash:
	$(MAKE) MEM=envm APP=$(APP) BOARD=$(BOARD_DIR) TYPE=$(TYPE) \
		DISPLAY_DRV=$(DISPLAY_DRV) TOUCH_DRV=$(TOUCH_DRV) \
		PORT=$(PORT) FRESH=$(FRESH) _flash_envm_impl

.PHONY: _flash_envm_impl
_flash_envm_impl: configure
	cmake --build $(BUILD_DIR) --target flash-$(APP)
build: configure
	cmake --build $(BUILD_DIR) --target $(APP)

openocd: configure
	"$(OPENOCD_BIN)" -c "set DEVICE $(OPENOCD_DEV)" -f board/microsemi-cortex-m3.cfg -c "gdb_port $(PORT)"

gdb: build
	$(eval ELF_PATH := $(call find_artifact,$(APP),elf))
	@test -f "$(GDB_SCRIPT)" || { echo "ERROR: Missing GDB script $(GDB_SCRIPT)"; exit 1; }
	@test -n "$(ELF_PATH)" -a -f "$(ELF_PATH)" || { echo "ERROR: Missing ELF for $(APP) in $(BUILD_DIR)"; exit 1; }
	"$(GDB_BIN)" -q "$(ELF_PATH)" -x "$(GDB_SCRIPT)"


.PHONY: _flash_envm_impl
_flash_envm_impl: configure
	cmake --build $(BUILD_DIR) --target flash-$(APP)
	
_flash_envm_impl: build
	$(eval BIN_PATH := $(call find_artifact,$(APP),bin))
	@test -n "$(BIN_PATH)" -a -f "$(BIN_PATH)" || { echo "ERROR: Missing BIN for $(APP) in $(BUILD_DIR)"; exit 1; }
	"$(OPENOCD_BIN)" \
		-c "set DEVICE $(OPENOCD_DEV)" \
		-f board/microsemi-cortex-m3.cfg \
		-c "init" \
		-c "reset halt" \
		-c "flash write_image erase $(BIN_PATH) 0x60000000 bin" \
		-c "verify_image $(BIN_PATH) 0x60000000 bin" \
		-c "reset run" \
		-c "shutdown"

clean:
	@if [ -d "$(BUILD_DIR)" ]; then cmake --build $(BUILD_DIR) --target clean; fi

distclean:
	cmake -E rm -rf build

# FPGA passthrough targets
_fpga_check:
	@test -f "$(FPGA_DIR)/Makefile" || { echo "ERROR: Missing FPGA Makefile at $(FPGA_DIR)/Makefile"; exit 1; }

fpga-help: _fpga_check
	$(MAKE) -C "$(FPGA_DIR)" help DESIGN=$(FPGA_DESIGN) CLEAN=$(FPGA_CLEAN)

fpga-create: _fpga_check
	$(MAKE) -C "$(FPGA_DIR)" create DESIGN=$(FPGA_DESIGN) CLEAN=$(FPGA_CLEAN)

fpga-synthesis: _fpga_check
	$(MAKE) -C "$(FPGA_DIR)" synthesis DESIGN=$(FPGA_DESIGN) CLEAN=$(FPGA_CLEAN)

fpga-pnr: _fpga_check
	$(MAKE) -C "$(FPGA_DIR)" pnr DESIGN=$(FPGA_DESIGN) CLEAN=$(FPGA_CLEAN)

fpga-timing: _fpga_check
	$(MAKE) -C "$(FPGA_DIR)" timing DESIGN=$(FPGA_DESIGN) CLEAN=$(FPGA_CLEAN)

fpga-bitfile: _fpga_check
	$(MAKE) -C "$(FPGA_DIR)" bitfile DESIGN=$(FPGA_DESIGN) CLEAN=$(FPGA_CLEAN)

fpga-program: _fpga_check
	$(MAKE) -C "$(FPGA_DIR)" program DESIGN=$(FPGA_DESIGN) CLEAN=$(FPGA_CLEAN)

fpga-all: _fpga_check
	$(MAKE) -C "$(FPGA_DIR)" all DESIGN=$(FPGA_DESIGN) CLEAN=$(FPGA_CLEAN)

fpga-clean-project: _fpga_check
	$(MAKE) -C "$(FPGA_DIR)" clean-project DESIGN=$(FPGA_DESIGN)

fpga-clean-build: _fpga_check
	$(MAKE) -C "$(FPGA_DIR)" clean-build