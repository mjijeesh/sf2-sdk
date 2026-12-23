# SmartFusion2 Bare-Metal CMake SDK (`sf2-sdk`)

A modern, modular, CMake-driven bare-metal firmware and FPGA hardware SDK for Microchip **SmartFusion2** SoC FPGAs (Arm Cortex-M3 Microcontroller Subsystem). Built for fast command-line compilation with Ninja, strict multi-board portability, automated Libero SoC FPGA project generation, per-application **LVGL v9.6.1** GUI isolation (via Git submodule), and one-command OpenOCD/GDB debugging or standalone eNVM flashing.

---

## Key Features

* **Zero IDE Lock-In (CMake + Presets + Ninja):** Configure and build firmware for volatile **eSRAM** rapid debugging or non-volatile **eNVM** Execute-in-Place (XIP) standalone boot using `CMakePresets.json`.
* **Reproducible FPGA Hardware Flow (`fpga-gen`):** Version-controlled Libero SoC TCL scripts under `bsp/<board>/fpga/` reconstruct the complete SmartDesign MSS, fabric interconnects, clock conditioning circuits (CCC), and pin constraints (`PDC`) with a single CMake target.
* **Clean Board Support Package (`bsp/`) Abstraction:** Switch seamlessly across SmartFusion2 boards (**M2S025 Creative Board**, **M2S010 Maker Board**, and **M2S090 Evaluation Kit**) without modifying application or middleware source files. Each BSP auto-latches user button idle polarities and centralizes pin mappings in `board_config.h`.
* **Complete MSS Peripheral Driver Suite (`drivers/`):** Bundled CMSIS startup assembly, linker scripts, Cortex-M3 HAL/NVIC utilities, and Microchip MSS drivers (`mss_gpio`, `mss_uart`, `mss_spi`, `mss_i2c`, `mss_timer`, `mss_rtc`, `mss_sys_services`).
* **Production-Ready Hardware & GUI Middleware (`middleware/`):**
  * **`spi_flash`:** External SPI NOR Flash driver (Microchip **SST26VF064B**) supporting JEDEC ID discovery, global block-protection unlock, 4 KB sector / 64 KB block / full-chip erase, and page-aligned buffered programming.
  * **`ymodem`:** CRC-16 YMODEM file-transfer receiver (`128 B` and `1024 B` blocks) streaming incoming serial payloads directly into external SPI NOR Flash over `MMUART_0`.
  * **`lcd_touch`:** High-throughput Waveshare 2.8" TFT Touch Shield driver (**HX8347D** `240×320` RGB565 display + **XPT2046** resistive touch controller) featuring register-level `MSS_SPI1` FIFO burst streaming, Cortex-M3 bit-band GPIO control, dual-speed SPI clock profiles, and 4-point touch calibration.
  * **`lvgl` (Git Submodule) & `lvgl_port`:** Upstream **LVGL v9.6.1** tracked cleanly as a pinned Git submodule (`middleware/lvgl`), paired with a SmartFusion2 hardware port (`1 ms` SysTick timebase, 8-byte-aligned 20-line partial strip renderer, XPT2046 pointer bridge, and `1 ms` integrating debounce + `650 ms` short/long-press GPIO keypad driver).
  * **Per-Application LVGL Isolation (`sf2_target_use_lvgl`):** Every GUI application compiles its own private `<app>_lvgl` archive against `<app>/config/lv_conf.h` and `<app>/config/lvgl_port_config.h` so unused widgets, fonts, and touch drivers are stripped completely via `-Wl,--gc-sections`.
* **10 Turnkey Progressive Examples (`examples/`):** Self-contained reference applications (`01` through `10`) progressing from LED blinky, UART, SPI loopback, interactive SPI flash CLI, and YMODEM firmware/asset loader up to full 3-tab LVGL v9 touch + hardware-button showcases.

---

## Repository Structure

```text
sf2-sdk/
├── .gitmodules                     # Tracks upstream LVGL v9.6.1 submodule at middleware/lvgl
├── CMakeLists.txt                  # Top-level CMake configuration & Cortex-M3 flags (`sf2_cpu_flags`)
├── CMakePresets.json               # Preconfigured eSRAM and eNVM build presets per board
├── cmake/
│   ├── microchip_tools.cmake       # SoftConsole ARM GCC, OpenOCD & Libero SoC path discovery
│   ├── sf2_helpers.cmake           # `add_sf2_example`, `openocd`, `debug`, `flash-envm`, `fpga-gen`
│   ├── sf2_envm.gdb.in             # GDB startup script template for eNVM hardware debugging
│   └── sf2_esram.gdb.in            # GDB startup script template for volatile eSRAM debugging
├── docs/
│   └── LVGL_DISPLAY_INTEGRATION_GUIDE.md  # Deep-dive guide on HX8347D GRAM/SPI & LVGL v9 porting
├── bsp/                            # Board Support Packages (clocks, pinouts, linkers, FPGA TCL)
│   ├── CMakeLists.txt              # Board & memory-profile selector (`BOARD`, `LINKER_TARGET`)
│   ├── bsp.h                       # Unified BSP API (LEDs, auto-polarity buttons, UART, SPI)
│   ├── m2s010_maker/               # DigiKey / Trenz M2S010 Maker Board BSP
│   ├── m2s025_creative/            # Future Electronics M2S025 Creative Board BSP + Libero FPGA TCL
│   └── m2s090_eval/                # Microchip M2S090 Security Evaluation Kit BSP
├── drivers/                        # SmartFusion2 CMSIS, Cortex-M3 HAL & MSS peripheral drivers
│   ├── CMSIS/                      # `startup_m2sxxx.S`, `system_m2sxxx.c` & device register headers
│   ├── hal/                        # Cortex-M3 NVIC & atomic hardware register accessors
│   └── mss/                        # MSS drivers: GPIO, UART, SPI, I2C, Timer, RTC, Sys Services
├── middleware/                     # Reusable device drivers, protocols & GUI engine
│   ├── CMakeLists.txt              # Submodule guard, middleware targets & `sf2_target_use_lvgl()`
│   ├── spi_flash/                  # SST26VF064B SPI0 NOR Flash driver
│   ├── ymodem/                     # YMODEM-CRC16 serial-to-SPI-flash receiver
│   ├── lcd_touch/                  # Waveshare 2.8" HX8347D LCD & XPT2046 Touch library
│   ├── lvgl/                       # [Git Submodule] Upstream LVGL graphics library (pinned @ v9.6.1)
│   └── lvgl_port/                  # SmartFusion2 LVGL v9 port (SysTick, HX8347D flush, Touch/Keypad)
└── examples/                       # Standalone progressive reference applications
    ├── 01_blinky/                  # GPIO output & software delay LED heartbeat
    ├── 02_uart_hello/              # MMUART_0 serial console greeting & formatted TX/RX
    ├── 03_spi_loopback/            # MSS SPI master frame configuration & MISO/MOSI loopback test
    ├── 04_spi_flash_cli/           # Interactive UART CLI for SST26VF064B SPI NOR Flash R/W/Erase
    ├── 05_ymodem_flash/            # YMODEM serial file uploader directly into external SPI Flash
    ├── 06_systick_timer/           # Cortex-M3 1 ms SysTick periodic interrupt timebase
    ├── 07_gpio_irq/                # Hardware edge-triggered push-button GPIO interrupts
    ├── 08_lcd_touch_demo/          # Bare-metal HX8347D 5-stage benchmark + XPT2046 touch canvas
    ├── 09_lvgl_widgets_demo/       # 3-tab LVGL v9 showcase (Touch + SW2/SW3 short/long navigation)
    └── 10_lvgl_keypad_demo/        # Touch-free LVGL v9 instrument UI (SW2/SW3 hardware buttons only)
```

---

## Getting the Code (Git Submodules)

Upstream **LVGL (`v9.6.1`)** is linked as a Git submodule at `middleware/lvgl` rather than copied into the repository tree. This keeps `sf2-sdk` lightweight while locking builds to an exact, reproducible LVGL release commit (`a57f5f688`).

### Fresh Clone (Recommended)

Pass `--recurse-submodules` (and optionally `--shallow-submodules` to avoid downloading LVGL's multi-year commit history):

```powershell
git clone --recurse-submodules --shallow-submodules https://github.com/<your-org>/sf2-sdk.git
cd sf2-sdk
```

### Existing Clone (If `middleware/lvgl` Is Empty)

If you already cloned `sf2-sdk` without `--recurse-submodules`, fetch the pinned submodule manually (note that `middleware/CMakeLists.txt` will also attempt to run this automatically during CMake configuration):

```powershell
git submodule update --init --recursive
```

### Switching Branches or Upgrading LVGL

* **Switching branches cleanly when submodule states differ:**
  ```powershell
  git switch --recurse-submodules main
  ```
* **Checking current submodule commit & tag:**
  ```powershell
  git submodule status
  # Expected:  a57f5f688... middleware/lvgl (v9.6.1)
  ```
  *(Note: Inside `middleware/lvgl`, Git operates in `detached HEAD` state at tag `v9.6.1` by design so the parent repository pins an immutable commit hash.)*
* **Upgrading LVGL to a newer tag in the future:**
  ```powershell
  git -C middleware/lvgl fetch --tags
  git -C middleware/lvgl checkout v9.6.2
  git add middleware/lvgl
  git commit -m "Bump LVGL submodule to v9.6.2"
  ```

---

## Prerequisites

Install the following tools on Windows or Linux (all compiler and JTAG utilities are bundled with **Microchip SoftConsole v2021.1+**):

1. **Git:** Required for cloning and submodule initialization.
2. **ARM Bare-Metal GNU Toolchain:** `arm-none-eabi-gcc`, `arm-none-eabi-gdb`, `arm-none-eabi-objcopy`, `arm-none-eabi-objdump`, `arm-none-eabi-size` (default path: `C:/Microchip/SoftConsole-v2021.1/arm-none-eabi-gcc/bin`).
3. **OpenOCD (Microsemi/Microchip Build):** Patched OpenOCD with FlashPro (`microsemi-flashpro`) JTAG support (default path: `C:/Microchip/SoftConsole-v2021.1/openocd/bin`).
4. **CMake:** Version `3.21` or newer.
5. **Ninja:** High-speed build generator (`ninja`).
6. **Microchip Libero SoC *(Optional)*:** Required only if regenerating the FPGA fabric bitstream via `--target fpga-gen` (default path: `C:/Microchip/Libero_SoC_2025.2/Libero_SoC/Designer/bin`).

> **Custom Tool Paths:** Override `TOOLCHAIN_DIR`, `OPENOCD_DIR`, or `LIBERO_DIR` on the CMake command line or in a local `CMakeUserPresets.json` without editing tracked files.

---

## Quick Start: Configure, Build, Flash & Debug

### 1. Configure a Build Preset

Choose a preset matching your board and desired memory profile:
* **`*-esram` (e.g., `m2s025-esram`):** Links code and data into internal `64 KB` eSRAM (`0x20000000`). Ideal for small peripheral examples (`01`–`08`) and instant GDB load-and-run cycles.
* **`*-envm` (e.g., `m2s025-envm`):** Links code and read-only assets into non-volatile `256 KB` eNVM (`0x60000000`, mirrored at `0x00000000`) while keeping `.data`, `.bss`, stack, and LVGL buffers in `64 KB` eSRAM. **Required for LVGL GUI examples (`09` and `10`)** and standalone power-on boot.

```powershell
# Example A: Fast eSRAM debug setup for bare-metal LCD/Touch test
cmake --preset m2s025-esram -DDEBUG_APP=08_lcd_touch_demo

# Example B: Size-optimized eNVM standalone setup for LVGL v9 Widgets Showcase
cmake --preset m2s025-envm -DCMAKE_BUILD_TYPE=MinSizeRel -DDEBUG_APP=09_lvgl_widgets_demo
```

### 2. Build a Specific Example (or All Examples)

Every example produces `.elf`, `.bin`, `.hex`, `.map`, and an annotated source disassembly `.lst`, followed by a Berkeley section-size summary:

```powershell
# Build only the selected LVGL example (compiles its isolated <app>_lvgl archive)
cmake --build build/m2s025-envm --target 09_lvgl_widgets_demo

# Or build the touch-free SW2/SW3 keypad LVGL example in the same build folder
cmake --build build/m2s025-envm --target 10_lvgl_keypad_demo
```

### 3. Program Standalone Firmware into eNVM (`flash-envm`)

For `-envm` builds, write `${DEBUG_APP}.bin` permanently to SmartFusion2 eNVM (`0x60000000`), verify byte-for-byte integrity, and reset the board in a single command:

```powershell
cmake --build build/m2s025-envm --target flash-envm
```

### 4. Interactive Hardware Debugging (`openocd` + `debug`)

To set breakpoints, inspect registers, or load an `-esram` image directly into RAM, open two terminals:

* **Terminal 1 — Start the FlashPro OpenOCD GDB Server:**
  ```powershell
  cmake --build build/m2s025-esram --target openocd
  ```

* **Terminal 2 — Launch `arm-none-eabi-gdb` and Halt at `main()`:**
  ```powershell
  cmake --build build/m2s025-esram --target debug
  ```

Open a serial monitor (PuTTY, Tera Term, or VS Code Serial Monitor) on the Creative Board's FTDI USB-UART COM port at **`115200 baud, 8-N-1`** to interact with CLIs and view runtime logs.

### 5. Regenerate the Libero SoC FPGA Project (`fpga-gen`)

If you need to rebuild or customize the SmartFusion2 MSS / FPGA fabric hardware design for the M2S025 Creative Board:

```powershell
cmake --build build/m2s025-envm --target fpga-gen
```
This runs `bsp/m2s025_creative/fpga/create_design.tcl` in Libero SoC and generates the complete project inside `build/m2s025-envm/fpga_project/`.

---

## Included Reference Examples (`examples/`)

### Summary Matrix

| Target Name | Directory | Memory Profile | Peripherals & Middleware | Description |
| :--- | :--- | :--- | :--- | :--- |
| `01_blinky` | `examples/01_blinky` | `esram` / `envm` | `MSS_GPIO`, `bsp` | Hardware bring-up toggling on-board user LEDs via the unified `bsp_led_*` API. |
| `02_uart_hello` | `examples/02_uart_hello` | `esram` / `envm` | `MSS_UART` (`MMUART_0`) | Serial console startup banner, formatted telemetry output, and character RX/TX handling at 115200 baud. |
| `03_spi_loopback` | `examples/03_spi_loopback` | `esram` / `envm` | `MSS_SPI` | Master-mode SPI frame setup and synchronous TX/RX data integrity verification. |
| `04_spi_flash_cli` | `examples/04_spi_flash_cli` | `esram` / `envm` | `MSS_SPI0`, `MSS_UART`, `spi_flash` | Interactive serial CLI to inspect JEDEC ID, read hex dumps, erase sectors, and write test pages on SST26VF064B NOR Flash. |
| `05_ymodem_flash` | `examples/05_ymodem_flash` | `esram` / `envm` | `MSS_UART`, `MSS_SPI0`, `ymodem`, `spi_flash` | Receives binary files from a PC terminal via YMODEM-CRC16 and streams them directly into external SPI NOR Flash. |
| `06_systick_timer` | `examples/06_systick_timer` | `esram` / `envm` | Cortex-M3 `SysTick` | Deterministic `1 ms` `SysTick_Handler` interrupt timebase driving non-blocking periodic tasks and LED heartbeats. |
| `07_gpio_irq` | `examples/07_gpio_irq` | `esram` / `envm` | `MSS_GPIO`, NVIC | Hardware edge-triggered GPIO interrupts on user push-buttons with ISR latch clearing and LED/UART feedback. |
| `08_lcd_touch_demo` | `examples/08_lcd_touch_demo` | `esram` / `envm` | `MSS_SPI1`, `MSS_GPIO`, `MSS_TIM1/2`, `lcd_touch` | 5-stage HX8347D display diagnostic & FPS benchmark suite, 4-point XPT2046 touch calibration, and interactive drawing pad. |
| `09_lvgl_widgets_demo` | `examples/09_lvgl_widgets_demo` | **`envm`** | `MSS_SPI1`, `SysTick`, `lcd_touch`, `lvgl`, `lvgl_port` | 3-tab **LVGL v9.6.1** showcase (`Gauges`, `Controls`, `Chart`) with hybrid calibration-free touch + `SW2`/`SW3` button control. |
| `10_lvgl_keypad_demo` | `examples/10_lvgl_keypad_demo` | **`envm`** | `MSS_SPI1`, `MSS_GPIO`, `SysTick`, `lvgl`, `lvgl_port` | Touch-free 2-page **LVGL v9.6.1** instrument panel driven purely by debounced `SW2` & `SW3` short/long button presses. |

---

### Detailed Example Walkthroughs

#### `01_blinky` — GPIO Output & BSP Bring-Up
* **Purpose:** Validate JTAG connectivity, linker script memory placement, MSS clock initialization (`SystemCoreClockUpdate()`), and `MSS_GPIO` outputs.
* **Behavior:** Calls `bsp_init()` (disabling the hardware watchdog and initializing LEDs, buttons, and `MMUART_0`) and toggles `LED0` (`MSS_GPIO_0`) continuously.

#### `02_uart_hello` — Serial Console Communication
* **Purpose:** Verify `MMUART_0` baud-rate generation from `PCLK0` and polled/FIFO character transmission and reception.
* **Behavior:** Outputs a formatted welcome header at `115200 8-N-1` over the on-board USB-UART bridge and echoes incoming terminal input with LED activity indication.

#### `03_spi_loopback` — MSS SPI Master Transfer Verification
* **Purpose:** Exercise `MSS_SPI` master initialization, clock divider configuration, protocol mode selection, and slave-select framing.
* **Behavior:** Transmits test byte/frame patterns across the user SPI bus and validates received MISO bytes against expected payloads, reporting pass/fail status over UART.

#### `04_spi_flash_cli` — Interactive SST26VF064B SPI NOR Flash Console
* **Purpose:** Demonstrate the `middleware/spi_flash` driver over `MSS_SPI0` (`MSS_SPI_SLAVE_0`) with an interactive command-line shell.
* **Behavior:** Unlocks SST26VF064B global block protection (`0x98`), reads the 3-byte JEDEC ID (`BF 26 43`), and exposes UART commands to dump flash memory pages in hex/ASCII, erase 4 KB sectors, program data buffers, and verify readback checksums.

#### `05_ymodem_flash` — YMODEM Serial-to-SPI-Flash Loader
* **Purpose:** Combine `middleware/ymodem` and `middleware/spi_flash` to provision external flash assets (font tables, FPGA images, or lookup tables) over standard UART.
* **Behavior:** Enters YMODEM-CRC16 receive mode (`'C'` handshake) on `MMUART_0`. Using Tera Term, ExtraPuTTY, or `sb --ymodem`, send any binary file from your PC; the firmware erases required flash sectors on the fly, writes 128 B / 1024 B blocks with CRC-16 validation, and reports total bytes programmed.

#### `06_systick_timer` — Cortex-M3 `1 ms` System Tick Timer
* **Purpose:** Configure the built-in Arm Cortex-M3 `SysTick` 24-bit down-counter using `SysTick_Config(SystemCoreClock / 1000u)`.
* **Behavior:** Generates an accurate `1 kHz` (`1 ms`) `SysTick_Handler` interrupt used as a monotonic millisecond uptime clock for non-blocking delays and periodic telemetry tasks.

#### `07_gpio_irq` — Hardware Push-Button External Interrupts
* **Purpose:** Configure `MSS_GPIO` pins in edge-interrupt mode (`GPIO8_IRQHandler` / `GPIO9_IRQHandler`) routed through the Cortex-M3 NVIC.
* **Behavior:** Responds asynchronously to user switch presses on the board, clears the GPIO IRQ latch, filters contact bounce, toggles user LEDs, and prints interrupt event counters over UART.

#### `08_lcd_touch_demo` — Bare-Metal HX8347D Benchmark & XPT2046 Drawing Pad
* **Purpose:** Validate full `MSS_SPI1` hardware signal integrity, maximum raw SPI pixel throughput, and resistive touch accuracy without GUI library overhead.
* **Behavior:**
  1. Executes a **5-stage visual & SPI stress suite**: SMPTE 8-color bars, smooth R/G/B bit-depth gradients, 1-pixel outer geometry frame + 20 px grid, 16×16 pixel checkerboard bus-switching stress test, and an `MSS_TIM2` hardware-timed throughput benchmark (`~17+ FPS`, `>2.6 MB/s` at 25 MHz SPI).
  2. Runs **4-point crosshair touch calibration** (`tp_adjust()`) with automatic XY-axis swap detection and a 15-second fallback to pre-calibrated portrait defaults.
  3. Launches a **color touch drawing canvas** with `RED`/`GRN`/`BLU`/`BLK` palette swatches, `CLR` reset, and on-demand `CAL` recalibration.

#### `09_lvgl_widgets_demo` — 3-Tab LVGL v9.6.1 Widgets Showcase (Touch + `SW2`/`SW3`)
* **Purpose:** Full-featured **LVGL v9.6.1** embedded dashboard combining calibration-free resistive touch with hardware tactile button navigation (`SW2` & `SW3`).
* **Behavior:**
  * Boots directly into a dark-themed 3-tab interface (**`Gauges`**, **`Controls`**, **`Chart`**) backed by a `32 KB` LVGL heap and an 8-byte-aligned 20-line (`9.6 KB`) partial strip buffer.
  * **`Gauges` Tab:** Interactive `270°` arc gauge (`Montserrat 20` readout), synchronized `SPI1 Bus Load` progress bar, `1 Hz` heartbeat LED, live `HH:MM:SS` uptime counter, live touch coordinate monitor, and `Sweep: AUTO/HOLD` toggle.
  * **`Controls` Tab:** Synchronized output level slider, physical `Board LED0` (`GPIO0`) and `Board LED1` (`GPIO1`) toggle switches, `Pause Auto-Sweep` switch, `Fast Chart (120 ms)` rate checkbox, and `Defaults` reset button.
  * **`Chart` Tab:** Dual-series (`Ch1` / `Ch2`) real-time scrolling waveform line chart with `Clear` action.
  * **Dual Input:** Operate every widget via touchscreen **or** Creative Board **`SW2` (`MSS_GPIO_8`)** (short tap = next item, `650 ms` hold = previous item) and **`SW3` (`MSS_GPIO_9`)** (short tap = select / `+10%` step, `650 ms` hold = next tab).

#### `10_lvgl_keypad_demo` — Touch-Free LVGL v9.6.1 Hardware Button UI (`SW2` / `SW3`)
* **Purpose:** Demonstrate per-application LVGL configuration isolation for instruments or enclosures that use an SPI display **without** a touchscreen.
* **Behavior:**
  * Its private `config/lvgl_port_config.h` sets `LVGL_PORT_USE_TOUCH 0` (completely stripping `Touch.c` and `XPT2046.c` from the binary), while `config/lv_conf.h` disables `LV_USE_CHART` and `LV_USE_SLIDER`—saving **~30 KB** of eNVM flash (`~185 KB` total `.text`).
  * Driven strictly by `1 ms` ISR-debounced **`SW2` (`MSS_GPIO_8`)** and **`SW3` (`MSS_GPIO_9`)** across two focus-grouped pages (**`1: Controls`** and **`2: Gauges`**) with a live top-bar hold timer (`[SW2 240ms]`, `[SW2 NEXT]`, `[SW2 PREV]`, `[SW3 SEL]`, `[SW3 PAGE]`), LED switches, mode selector (`Manual` / `Triangle` / `Pulse`), sample-rate cycler, over-75% alert threshold LED, and `-10%` / `+10%` manual gauge steppers.

> **Full Display & LVGL Architecture Guide:** See [`docs/LVGL_DISPLAY_INTEGRATION_GUIDE.md`](docs/LVGL_DISPLAY_INTEGRATION_GUIDE.md) for a beginner-friendly explanation of HX8347D GRAM windowing, RGB565 byte-swapping, partial-buffer rendering, `SysTick` button debouncing, and creating custom LVGL apps.

---

## Board Support Packages (`bsp/`) & Pin Mapping

| Board Target (`-DBOARD=...`) | Silicon Die | Memory (`eNVM` / `eSRAM`) | Console UART | Primary Board Peripherals Configured |
| :--- | :--- | :--- | :--- | :--- |
| `m2s025_creative` | `M2S025` | `256 KB` / `64 KB` | `MMUART_0` (`115200`) | `LED0`/`LED1` (`GPIO0/1`), `SW2`/`SW3` (`GPIO8/9`), `SPI0` SST26VF064B Flash, `SPI1` Arduino LCD/Touch Shield, Libero FPGA TCL |
| `m2s010_maker` | `M2S010` | `256 KB` / `64 KB` | `MMUART_0` (`115200`) | User LEDs, Push-Buttons, `SPI0` / `SPI1` expansion headers |
| `m2s090_eval` | `M2S090` | `512 KB` / `64 KB` | `MMUART_0` (`115200`) | User LEDs, Push-Buttons, `SPI0` Flash & expansion headers |

### M2S025 Creative Board Pin Reference (`bsp/m2s025_creative/board_config.h`)

> **Important Note on Creative Board Switches:** Silkscreen **`SW1`** on the Future Electronics M2S025 Creative Board is wired to **`DEVRST_N`** (Hardware Reset) and cannot be read as a user GPIO. User push-buttons are **`SW2` (`MSS_GPIO_8`, FPGA pin `H12`)** and **`SW3` (`MSS_GPIO_9`, FPGA pin `H13`)**. On startup, `bsp_init()` automatically latches each button's resting level so button APIs work regardless of active-high or active-low FPGA fabric polarity.

| Function | SmartFusion2 Resource | Macro in `board_config.h` | Notes |
| :--- | :--- | :--- | :--- |
| **User LED 0 / LED 1** | `MSS_GPIO_0` / `MSS_GPIO_1` | `BOARD_LED0_GPIO` / `BOARD_LED1_GPIO` | Pins `K16` / `N16` |
| **User Switch `SW2`** | `MSS_GPIO_8` (Pin `H12`) | `BOARD_SW2_GPIO` (`BOARD_SW2_ID = 0`) | LVGL Next (`tap`) / Prev (`hold`) |
| **User Switch `SW3`** | `MSS_GPIO_9` (Pin `H13`) | `BOARD_SW3_GPIO` (`BOARD_SW3_ID = 1`) | LVGL Select (`tap`) / Page (`hold`) |
| **Reset Switch `SW1`** | `DEVRST_N` | *Hardware Reset* | Resets MSS & FPGA fabric |
| **USB Debug UART** | `MMUART_0` (`&g_mss_uart0`) | `BOARD_DEBUG_UART` | `115200 8-N-1` via FTDI USB |
| **On-Board SPI Flash** | `MSS_SPI0` (`SLAVE_0`) | `BOARD_FLASH_SPI` | Microchip `SST26VF064B` (64 Mbit) |
| **Shield SPI Bus** | `MSS_SPI1` (`MODE3`) | `BOARD_LCD_SPI_INSTANCE` | `CLK_DIV=4` (LCD), `CLK_DIV=64` (Touch) |
| **Shield microSD CS** | `MSS_GPIO_2` | `BOARD_SD_CS_GPIO` | Driven `HIGH` to prevent MISO contention |
| **Shield Touch CS** | `MSS_GPIO_3` | `BOARD_TOUCH_CS_GPIO` | Active-Low (`XPT2046`) |
| **Shield LCD CS** | `MSS_GPIO_4` | `BOARD_LCD_CS_GPIO` | Active-Low (`HX8347D`) |
| **Shield Backlight** | `MSS_GPIO_5` | `BOARD_LCD_BKL_GPIO` | Active-High (`1` = Backlight ON) |
| **Shield Data/Cmd** | `MSS_GPIO_6` | `BOARD_LCD_DC_GPIO` | `0` = Register Index, `1` = GRAM Data |
| **Shield Touch IRQ** | `MSS_GPIO_7` | `BOARD_TOUCH_IRQ_GPIO` | Active-Low pen-down signal |

### Adding a Custom Board

1. Copy `bsp/m2s025_creative/` to `bsp/<your_board>/`.
2. Replace `drivers_config/sys_config/` with the `sys_config` files exported by **Libero SoC** for your MSS clock and DDR/FDDR configuration.
3. Update `board_config.h` and `bsp_<your_board>.c` with your LED, button, UART, and SPI pin assignments, and set `BOARD_OPENOCD_DEVICE` (e.g., `M2S010`, `M2S025`, `M2S050`, `M2S090`) in `bsp/<your_board>/CMakeLists.txt`.
4. Add `<your_board>-esram` and `<your_board>-envm` configure presets to `CMakePresets.json`.

---

## Creating a New Per-App LVGL Project

Because `middleware/CMakeLists.txt` compiles LVGL per target via `sf2_target_use_lvgl()`, each GUI application owns an isolated widget set, heap size, and input configuration:

1. Create `examples/11_my_gui_app/config/` containing `lv_conf.h` and `lvgl_port_config.h` (copy from `10_lvgl_keypad_demo/config/` as a minimal template).
2. Tailor `config/lv_conf.h` (enable only required `LV_USE_*` widgets and fonts; keep `LV_DRAW_BUF_STRIDE_ALIGN 1` and `LV_ATTRIBUTE_MEM_ALIGN __attribute__((aligned(4)))`).
3. Tailor `config/lvgl_port_config.h` (`LVGL_PORT_USE_TOUCH` and `LVGL_PORT_USE_KEYPAD`).
4. Create `examples/11_my_gui_app/CMakeLists.txt`:
   ```cmake
   add_sf2_example(11_my_gui_app
       main.c
   )

   sf2_target_use_lvgl(11_my_gui_app
       CONFIG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/config
   )
   ```
5. Register `add_subdirectory(11_my_gui_app)` in `examples/CMakeLists.txt` and build with an `-envm` preset (`-DCMAKE_BUILD_TYPE=MinSizeRel`).

---

## Memory Execution Profiles (`esram` vs. `envm`)

| Profile | Linker Script | Code (`.text`, `.rodata`) | RAM (`.data`, `.bss`, Heap, Stack) | Best For |
| :--- | :--- | :--- | :--- | :--- |
| **`esram`** | `debug-in-microsemi-smartfusion2-esram.ld` | `64 KB` eSRAM (`0x20000000`) | Shares same `64 KB` eSRAM | Fast GDB iteration on compact driver apps (`01`–`08`); zero flash wear. |
| **`envm`** | `debug-in-microsemi-smartfusion2-envm.ld` | `256 KB` eNVM (`0x60000000` / `0x00000000`) | Dedicated full `64 KB` eSRAM (`0x20000000`) | LVGL v9 GUI apps (`09`, `10`), large firmware images, and standalone power-up boot via `flash-envm`. |

---

## License

Provided for bare-metal firmware development, FPGA-SoC evaluation, and educational use on Microchip SmartFusion2 platforms. Refer to individual vendor and upstream component headers in `drivers/` (Microchip/Microsemi) and the `middleware/lvgl` submodule (MIT License) for applicable copyright notices.