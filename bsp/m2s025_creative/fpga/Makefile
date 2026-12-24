SHELL      := cmd.exe
LIBERO     ?= libero.exe
DESIGN     ?= waveshare_lcd
MODE       ?= CREATE
CLEAN      ?= 0
BUILD_DIR  ?= $(CURDIR)/build
LOG_DIR    := $(BUILD_DIR)/logs
TCL_SCRIPT := $(CURDIR)/scripts/create_design.tcl

CLEAN_FLAG := $(if $(filter 1 true TRUE yes YES,$(CLEAN)),CLEAN,)
SCRIPT_ARGS_VAL := $(strip $(DESIGN) $(MODE) $(CLEAN_FLAG) $(BUILD_DIR))

.PHONY: help create synthesis pnr timing bitfile program all clean-build clean-project libero-run

help:
	@echo.
	@echo Libero SoC 2025.2 FPGA Build Flow (SmartFusion2 M2S025)
	@echo ============================================================================
	@echo Usage:
	@echo   make [DESIGN=^<name^>] [CLEAN=0^|1] [BUILD_DIR=^<dir^>] [LIBERO=^<exe^>] ^<target^>
	@echo.
	@echo Targets:
	@echo   create        Create project (or open existing with warning)
	@echo   synthesis     Run SYNTHESIZE (creates project first if missing)
	@echo   pnr           Run SYNTHESIZE + PLACEROUTE
	@echo   timing        Run SYNTHESIZE + PLACEROUTE + VERIFYTIMING
	@echo   bitfile       Run through programming data/file generation
	@echo   program       Run SYNTHESIZE + PLACEROUTE + PROGRAMDEVICE
	@echo   all           Run full flow through PROGRAMDEVICE
	@echo   clean-project Remove only $(BUILD_DIR)\m2s_$(DESIGN)
	@echo   clean-build   Remove entire $(BUILD_DIR) directory
	@echo   help          Show this help menu
	@echo.
	@echo Defaults:
	@echo   DESIGN    = $(DESIGN)
	@echo   MODE      = $(MODE)
	@echo   CLEAN     = $(CLEAN)
	@echo   BUILD_DIR = $(BUILD_DIR)
	@echo   LIBERO    = $(LIBERO)
	@echo.
	@echo Examples:
	@echo   make create DESIGN=waveshare_lcd
	@echo   make timing DESIGN=basic
	@echo   make program DESIGN=waveshare_lcd
	@echo   make synthesis DESIGN=waveshare_lcd CLEAN=1
	@echo   make clean-project DESIGN=ddr

$(LOG_DIR):
	if not exist "$(subst /,\,$(LOG_DIR))" mkdir "$(subst /,\,$(LOG_DIR))"

libero-run: $(LOG_DIR)
	$(LIBERO) "SCRIPT:$(TCL_SCRIPT)" "SCRIPT_ARGS:$(SCRIPT_ARGS_VAL)" "LOGFILE:$(LOG_DIR)/$(DESIGN)_$(MODE).log"

create:
	$(MAKE) MODE=CREATE libero-run

synthesis:
	$(MAKE) MODE=SYNTHESIZE libero-run

pnr:
	$(MAKE) MODE=PLACE_AND_ROUTE libero-run

timing:
	$(MAKE) MODE=VERIFY_TIMING libero-run

bitfile:
	$(MAKE) MODE=BITFILE libero-run

program:
	$(MAKE) MODE=PROGRAM libero-run

all:
	$(MAKE) MODE=ALL libero-run

clean-project:
	if exist "$(subst /,\,$(BUILD_DIR)\m2s_$(DESIGN))" rmdir /s /q "$(subst /,\,$(BUILD_DIR)\m2s_$(DESIGN))"

clean-build:
	if exist "$(subst /,\,$(BUILD_DIR))" rmdir /s /q "$(subst /,\,$(BUILD_DIR))"