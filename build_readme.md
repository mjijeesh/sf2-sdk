# SmartFusion2 SDK (`sf2-sdk`) — Build & Terminal Guide

This guide documents the full hardware (Libero SoC 2025.2) and firmware (ARM GCC / CMake / Ninja / OpenOCD) build workflow for **`sf2-sdk`**, with clear guidance on which terminal to use on Windows, Linux, and macOS.

---

## Which Terminal Should You Use?

Different build tools in this repo have different quoting and shell expectations:

| OS / Workflow | Recommended Terminal | Why |
| :--- | :--- | :--- |
| **Windows — CMake + Libero (`fpga_create`, `fpga_program`)** | **Command Prompt (`cmd.exe`)** | Passes `-DCMAKE_TOOLCHAIN_FILE=...` and `SCRIPT_ARGS` verbatim without PowerShell argument-splitting or dot-token quirks. |
| **Windows — Board-local FPGA `Makefile`** | **Command Prompt (`cmd.exe`)** or **PowerShell** | `bsp/m2s025_creative/fpga/Makefile` sets `SHELL := cmd.exe` and invokes `libero.exe`. |
| **Windows — Top-Level SDK `Makefile` (`make build`, `make gdb`, `make flash`)** | **Git Bash**, **MSYS2**, or **WSL** | The root `Makefile` uses POSIX shell constructs (`test`, `find`, `uname -s`, `ls -1`). |
| **Windows — PowerShell (when necessary)** | **PowerShell 7+** (quote `-D` flags or use `--%`) | Avoid unquoted `cmake -S . -B ... --fresh` lines with dots/slashes; prefer `cmd.exe` for CMake configure. |
| **Linux / macOS — Firmware & CMake** | **Bash / Zsh** | Native support for CMake, Ninja, `arm-none-eabi-gcc`, and OpenOCD. Note that `libero.exe` is Windows-only unless running a Linux Libero install via your board's `LIBERO_EXE` override. |

---

## Prerequisites & Tool Paths

* **ARM Bare-Metal Toolchain:** SoftConsole `arm-none-eabi-gcc` (e.g., `C:/Microchip/SoftConsole-v2021.1/arm-none-eabi-gcc/bin`).
* **CMake & Ninja:** CMake `3.21+` and `ninja`.
* **OpenOCD:** Microsemi/Microchip FlashPro-capable OpenOCD (`microsemi-cortex-m3.cfg`).
* **Libero SoC 2025.2:** Required for FPGA project creation, synthesis, P&R, timing, bitfile generation, and programming (`libero.exe`).
* **Toolchain File Note:** `cmake/arm-none-eabi.cmake` defines the ARM cross-compiler paths and must be passed via `-DCMAKE_TOOLCHAIN_FILE=...` (or via `CMakePresets.json`) before `project()` runs.

---

## End-to-End Workflow: Fresh FPGA + `09_lvgl_widgets_demo`

### Step 1: Configure CMake with FPGA Enabled (`cmd.exe` on Windows)

Open **Command Prompt (`cmd.exe`)** at the repository root:

```cmd
cd C:\Users\jijeesh\git\sf2-sdk
cmake -S . -B build_sdk -DSF2_ENABLE_FPGA=ON -DFPGA_DESIGN=waveshare_lcd -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake --fresh
```

* **Expected result:** GNU ARM compiler identification succeeds and `build_sdk` is generated.

### Step 2: Create & Program the FPGA Design

```cmd
cmake --build build_sdk --target fpga_create
cmake --build build_sdk --target fpga_program
```

* **Logs:** Inspect `build_sdk\fpga_logs\waveshare_lcd_CREATE.log` and `waveshare_lcd_PROGRAM.log` if any target exits non-zero.
* **Existing project behavior:** `create_design.tcl` opens an existing `.prjx` with a warning instead of failing. To wipe and recreate, pass `CLEAN` (or `RECREATE` / `FORCE`) in `SCRIPT_ARGS`, or set `overwrite_prj 1` in the manifest.

### Step 3: Export Firmware / MSS Config (`sys_config`)

If you modified clocks, peripherals, or SmartDesign MSS settings in `waveshare_lcd`:

1. Open the generated `.prjx` in **Libero SoC 2025.2**.
2. Export/generate the MSS firmware configuration (`sys_config`).
3. Copy the updated `sys_config.c`, `sys_config.h`, and `sys_config_mss_clocks.h` into:
   `bsp\m2s025_creative\drivers_config\sys_config\`

### Step 4: Build & Flash `09_lvgl_widgets_demo` (`envm`)

`09_lvgl_widgets_demo` targets **`envm`** (256 KB eNVM + 64 KB eSRAM) rather than volatile `esram`.

* **Via `cmd.exe` + CMake Presets:**
  ```cmd
  cmake --preset m2s025-envm --fresh
  cmake --build build\m2s025-envm --target 09_lvgl_widgets_demo
  cmake --build build\m2s025-envm --target flash-09_lvgl_widgets_demo
  ```
* **Via Git Bash / WSL + Top-Level `Makefile`:**
  ```bash
  make flash BOARD=m2s025_creative APP=09_lvgl_widgets_demo FRESH=1
  ```

### Step 5: Verify Runtime

* Connect a serial terminal to the board's FTDI USB-UART port at **`115200 baud, 8-N-1`**.
* Confirm the Waveshare LCD boots into the 3-tab LVGL UI (`Gauges`, `Controls`, `Chart`) and responds to touch and `SW2`/`SW3`.

---

## Alternative Workflows & Shortcuts

### Board-Local FPGA `Makefile` (`bsp/m2s025_creative/fpga`)

```cmd
cd C:\Users\jijeesh\git\sf2-sdk\bsp\m2s025_creative\fpga
make help
make create DESIGN=waveshare_lcd CLEAN=1
make synthesis DESIGN=waveshare_lcd
make pnr DESIGN=waveshare_lcd
make timing DESIGN=waveshare_lcd
make bitfile DESIGN=waveshare_lcd
make program DESIGN=waveshare_lcd
make clean-project DESIGN=waveshare_lcd
```

### Libero GUI (**Execute Script**)

* **Script file:** Full Windows path to `bsp\m2s025_creative\fpga\scripts\create_design.tcl` (avoid root-relative `/bsp/...` paths).
* **Arguments (no quotes):**
  * `waveshare_lcd`
  * `waveshare_lcd SYNTHESIZE`
  * `waveshare_lcd PROGRAM`
  * `waveshare_lcd SYNTHESIZE CLEAN`

### Adding a New FPGA Design Manifest

1. Create `bsp/m2s025_creative/fpga/scripts/designs/<new_design>.tcl` with `prj_name`, `top_module`, `top_root`, `design_sources`, `io_pdc_files`, and `overwrite_prj`.
2. Reconfigure CMake with `-DFPGA_DESIGN=<new_design> --fresh` (or pass `DESIGN=<new_design>` to `make`).

---

## Troubleshooting Quick Reference

* **PowerShell splits `-DCMAKE_TOOLCHAIN_FILE=...` or ignores `--fresh`:** Switch to `cmd.exe` for CMake configure commands, or quote `-D` arguments and delete the build folder before reconfiguring.
* **`No CMAKE_C_COMPILER could be found`:** Confirm `arm-none-eabi-gcc.exe` exists under `TOOLCHAIN_DIR` and that `-DCMAKE_TOOLCHAIN_FILE` is set on the initial configure.
* **`make program` fails with `Error 1`:** Check `build\logs\waveshare_lcd_PROGRAM.log` for JTAG/power issues, locked `.prjx` files in Libero GUI, or missing `design_sources` entries.
* **Stale CMake options:** Pass `--fresh` or remove the build directory (`build_sdk`, `build/m2s025-envm`, or `build/logs`).