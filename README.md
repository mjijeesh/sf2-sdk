# SmartFusion2 Bare-Metal CMake SDK (`sf2-sdk`)

A modern, modular, CMake-driven bare-metal firmware SDK for Microchip **SmartFusion2** SoC FPGAs (Cortex-M3 MSS). Designed for fast builds with Ninja, seamless multi-board portability, and one-command OpenOCD/GDB debugging from eSRAM or eNVM.

## Key Features

* **Modern CMake + Presets Workflow:** Zero IDE lock-in. Configure and build for eSRAM debugging or eNVM Execute-in-Place (XIP) using `CMakePresets.json` and Ninja.
* **Clean Board Support Package (`bsp/`) Abstraction:** Switch between hardware targets (such as the **M2S025 Creative Board** and **M2S010 Maker Board**) without changing application or middleware code.
* **Full MSS Peripheral Driver Suite (`drivers/`):** Includes CMSIS startup/system code, Cortex-M3 HAL, and SmartFusion2 MSS drivers (`mss_gpio`, `mss_uart`, `mss_spi`, `mss_i2c`, `mss_timer`, `mss_rtc`, `mss_sys_services`).
* **Reusable Hardware Middleware (`middleware/`):**
  * **`lcd_touch`:** High-throughput Waveshare 2.8" TFT Touch Shield driver (**HX8347D** 240×320 RGB565 display + **XPT2046** resistive touch controller) featuring register-level MSS SPI FIFO burst streaming, Cortex-M3 bit-band GPIO control, dual-speed SPI clock profiles, and 4-point touch calibration.
* **Turnkey Example Applications (`examples/`):** Progressive peripheral demos (`01` through `08`) ranging from basic GPIO, UART, and Timers up to SPI flash, I2C, System Services, external interrupts, and full SPI LCD/Touch graphics.

## Repository Structure

```text
sf2-sdk/
├── CMakeLists.txt              # Top-level CMake build configuration
├── CMakePresets.json           # Preconfigured build presets (eSRAM & eNVM)
├── cmake/                      # ARM GCC toolchain & OpenOCD/GDB helper scripts
├── bsp/                        # Board Support Packages (clocks, pinouts, linkers)
│   ├── bsp.h                   # Unified BSP interface (bsp_init, LEDs, debug UART)
│   ├── m2s010_maker/           # Digikey / Trenz M2S010 Maker Board BSP
│   └── m2s025_creative/        # Future Electronics M2S025 Creative Board BSP
├── drivers/                    # SmartFusion2 CMSIS, Cortex-M3 HAL & MSS drivers
│   ├── CMSIS/                  # Startup assembly, linker scripts & system_m2sxxx
│   ├── hal/                    # Hardware abstraction & NVIC support
│   └── mss/                    # MSS peripheral drivers (GPIO, SPI, UART, Timer, etc.)
├── middleware/                 # Reusable device drivers & protocol stacks
│   └── lcd_touch/              # Waveshare 2.8" HX8347D LCD & XPT2046 Touch library
└── examples/                   # Standalone progressive example applications
    ├── 01_blinky/              # GPIO output & SysTick/software delay LED blinky
    ├── 02_uart_echo/           # MMUART polled & interrupt-driven serial console
    ├── 03_timer_irq/           # MSS Timer periodic & one-shot hardware interrupts
    ├── 04_spi_flash/           # MSS SPI0 external NOR Flash JEDEC ID & R/W test
    ├── 05_i2c_scanner/         # MSS I2C bus address scanner & sensor probe
    ├── 06_sys_services/        # MSS System Services (Device Serial, Digest, RNG)
    ├── 07_gpio_irq/            # MSS GPIO push-button external edge interrupts
    └── 08_lcd_touch_demo/      # HX8347D LCD benchmark suite + XPT2046 touch canvas
```

## Prerequisites

Ensure the following tools are installed and available in your system `PATH` (or bundled via Microchip **SoftConsole v2021.1+**):

1. **ARM GNU Toolchain:** `arm-none-eabi-gcc`, `arm-none-eabi-gdb`, `arm-none-eabi-objcopy`, `arm-none-eabi-size`
2. **CMake:** Version `3.20` or newer
3. **Ninja:** Fast build generator (`ninja`)
4. **OpenOCD:** Microsemi/Microchip patched OpenOCD with FlashPro (`microsemi-flashpro`) support for SmartFusion2 JTAG debugging

## Quick Start: Build & Run

### 1. Configure a Build Preset

Select the preset matching your target board and memory execution target (for example, `m2s025-esram` for fast RAM debugging on the M2S025 Creative Board) and choose which example target `debug` should load:

```powershell
cmake --preset m2s025-esram -DDEBUG_APP=08_lcd_touch_demo
```

*(Tip: If switching boards or reconfiguring an existing build folder, clear the build directory first or pass `--fresh` on CMake 3.24+.)*

### 2. Build All Targets (or a Specific Example)

Build the entire SDK and all examples (`01` through `08`):

```powershell
cmake --build build/m2s025-esram
```

Or build a single example target directly:

```powershell
cmake --build build/m2s025-esram --target 08_lcd_touch_demo
```

### 3. Debug / Run on Hardware via OpenOCD & GDB

Open two terminals:

* **Terminal 1 — Start OpenOCD JTAG Server:**
  ```powershell
  cmake --build build/m2s025-esram --target openocd
  ```

* **Terminal 2 — Load & Debug via GDB:**
  ```powershell
  cmake --build build/m2s025-esram --target debug
  ```

Connect a serial terminal (PuTTY, Tera Term, or VS Code Serial Monitor) to the board's USB-UART COM port at **115200 baud, 8-N-1** to view diagnostic logs and benchmark telemetry.

---

## Included Examples (`examples/`)

Every subdirectory under `examples/` compiles into standalone `.elf`, `.bin`, and `.hex` images linked against `sf2_bsp` and `sf2_drivers`.

### Summary Table

| Target Name | Directory | MSS Peripherals Used | Description |
| :--- | :--- | :--- | :--- |
| `01_blinky` | `examples/01_blinky` | `MSS_GPIO` | Basic hardware bring-up toggling on-board user LEDs via the unified `bsp_led_*` API. |
| `02_uart_echo` | `examples/02_uart_echo` | `MSS_UART` (`MMUART_0`) | Serial console banner, formatted output, and interactive RX/TX character echo at 115200 baud. |
| `03_timer_irq` | `examples/03_timer_irq` | `MSS_TIM1` / `MSS_TIM2`, NVIC | Hardware 32-bit timer periodic interrupt generation (`Timer1_IRQHandler`) driving deterministic tasks. |
| `04_spi_flash` | `examples/04_spi_flash` | `MSS_SPI0` | Queries JEDEC Manufacturer/Device ID and performs sector erase, page program, and readback verification on on-board SPI NOR Flash (e.g., SST26VF064B). |
| `05_i2c_scanner` | `examples/05_i2c_scanner` | `MSS_I2C0` / `MSS_I2C1` | Scans all 7-bit I2C addresses (`0x08`–`0x77`) on the board's expansion bus and prints discovered slave devices over UART. |
| `06_sys_services` | `examples/06_sys_services` | `MSS_SYS` (System Controller) | Reads the unique 128-bit SmartFusion2 Device Serial Number (DSN), UserCode/Design Version, and exercises hardware System Controller services. |
| `07_gpio_irq` | `examples/07_gpio_irq` | `MSS_GPIO`, NVIC | Configures on-board push-buttons with hardware edge-triggered GPIO interrupts (`GPIO*_IRQHandler`), software debouncing, and LED/UART state feedback. |
| `08_lcd_touch_demo` | `examples/08_lcd_touch_demo` | `MSS_SPI1`, `MSS_GPIO`, `MSS_TIM1/2` | Full Waveshare 2.8" TFT Shield suite: 5-stage visual/SPI stress diagnostics, hardware FPS/KBps benchmark, 4-point XPT2046 touch calibration, and drawing pad. |

---

### Detailed Example Guide

#### `01_blinky` — GPIO Output & BSP Bring-Up
* **Goal:** Verify JTAG connection, linker script execution (eSRAM or eNVM), clock initialization (`SystemCoreClockUpdate()`), and `MSS_GPIO` output configuration.
* **What it does:** Initializes the active board via `bsp_init()`, prints the active `BOARD_NAME` over the debug UART, and continuously toggles the on-board user LEDs (`bsp_led_toggle()`) at a visible heartbeat interval.

#### `02_uart_echo` — Polled & Interrupt-Driven Serial Console
* **Goal:** Demonstrate `mss_uart` configuration (`115200 8-N-1`) and bidirectional serial I/O.
* **What it does:** Prints an interactive startup prompt over `bsp_get_debug_uart()` (`MMUART_0`), listens for incoming keystrokes in the UART RX FIFO, echoes typed characters back to the terminal, and toggles an LED on activity.

#### `03_timer_irq` — Hardware Timer Periodic Interrupts
* **Goal:** Configure SmartFusion2 32-bit APB timers (`MSS_TIM1` / `MSS_TIM2`) and Cortex-M3 NVIC interrupt routing.
* **What it does:** Computes the exact reload count from `g_FrequencyPCLK0`, configures `MSS_TIM1` in periodic mode, enables the timer IRQ, and increments a tick counter inside `Timer1_IRQHandler()` to trigger precise 1 Hz LED blinks and UART status timestamps.

#### `04_spi_flash` — External SPI NOR Flash Access
* **Goal:** Validate `MSS_SPI0` master-mode framing, slave-select handling, and non-volatile flash memory commands.
* **What it does:** Communicates with the board's dedicated SPI flash (such as the Microchip **SST26VF064B** on the Creative Board), unlocks global block protection if needed, reads and logs the 3-byte JEDEC ID (`0x9F`), erases a test sector, writes a test pattern buffer, and verifies byte-for-byte readback integrity.

#### `05_i2c_scanner` — 7-Bit I2C Bus Device Discovery
* **Goal:** Verify `MSS_I2C` clock generation, master transaction state machines, and ACK/NACK timeout handling.
* **What it does:** Initializes the board's primary `MSS_I2C` instance at 100 kHz standard mode, probes every valid 7-bit slave address (`0x08` through `0x77`), and prints a formatted hexadecimal grid table (`--` for empty, `XX` for ACKed address) over the debug UART.

#### `06_sys_services` — SmartFusion2 System Controller Services
* **Goal:** Use `mss_sys_services` to communicate with the dedicated SmartFusion2 System Controller via the COMM_BLK interface.
* **What it does:** Initializes the System Services driver, retrieves the factory-programmed 128-bit **Device Serial Number (DSN)**, queries silicon/design version metadata, and exercises built-in cryptographic/NRBG (Non-Deterministic Random Bit Generator) services, printing hex dumps to the console.

#### `07_gpio_irq` — External Push-Button GPIO Interrupts
* **Goal:** Demonstrate asynchronous hardware edge interrupts using `MSS_GPIO_config(..., MSS_GPIO_INPUT_MODE | MSS_GPIO_IRQ_EDGE_NEGATIVE)` and NVIC handlers.
* **What it does:** Maps the board's user push-button(s) to their dedicated `GPIOx_IRQHandler`, clears the hardware interrupt latch inside the ISR, applies clean press debouncing, toggles the board LEDs immediately on button press, and logs press counts over UART while the CPU idles in `__WFI()`.

#### `08_lcd_touch_demo` — Waveshare 2.8" SPI LCD (`HX8347D`) & Touch (`XPT2046`)
* **Goal:** Showcase high-speed register-level `MSS_SPI1` FIFO streaming, dual-slave SPI clock profile switching, and full middleware integration (`lcd_touch`).
* **What it does:**
  1. Runs a **5-stage visual & SPI signal diagnostic suite** (8-bar SMPTE color bars, smooth R/G/B bit gradients, 1-pixel outer border & 20 px alignment grid, 16×16 high-frequency checkerboard stress test, and an `MSS_TIM2` microsecond benchmark reporting FPS and `KB/s`).
  2. Launches **4-point resistive touch calibration** (`tp_adjust()`) with automatic XY-swap detection, outlier filtering, and a 2-retry / 15-second fallback to pre-calibrated defaults.
  3. Opens an **interactive drawing pad** (`tp_dialog()` / `tp_draw_board()`) featuring Red/Green/Blue/Black color swatches, on-demand `CAL` recalibration, and `CLR` canvas reset.
  * *Full hardware wiring & troubleshooting guide:* [`examples/08_lcd_touch_demo/README.md`](examples/08_lcd_touch_demo/README.md)

---

## Supported Boards (`bsp/`)

| Board Directory | Target Device | Default Debug UART | Features Configured |
| :--- | :--- | :--- | :--- |
| `bsp/m2s025_creative` | `M2S025` | `MMUART_0` (115200) | User LEDs, Push-Buttons, `MSS_SPI0` Flash, `MSS_SPI1` Arduino Shield Header |
| `bsp/m2s010_maker` | `M2S010` | `MMUART_0` (115200) | User LEDs, Push-Buttons, `MSS_SPI0` / `MSS_SPI1` expansion headers |

### Adding a Custom Board

1. Copy an existing folder under `bsp/` (e.g., `bsp/m2s025_creative`) to `bsp/<your_board>/`.
2. Replace `drivers_config/sys_config/` with the `sys_config` files exported from your **Libero SoC** MSS design.
3. Update `board_config.h` with your board's LED, Button, UART, and SPI/GPIO pin mappings.
4. Add a preset entry in `CMakePresets.json` setting `-DBOARD=<your_board>`.

---

## Middleware: `lcd_touch` (`HX8347D` + `XPT2046`)

Located in `middleware/lcd_touch`, this library provides high-performance display and resistive touch support for the **Waveshare 2.8" TFT Touch Shield** over SmartFusion2 `MSS_SPI1`:

* **Display Controller (`HX8347D.c` / `HX8347D.h`):**
  * Native `240 × 320` RGB565 portrait mode with full Gamma 2.2 calibration.
  * Uses direct register-level MSS SPI FIFO streaming (`SPI.c`) and Cortex-M3 `GPIO_BITBAND` macros for ~17+ FPS full-screen clears (`>2.6 MB/s` throughput at 25 MHz SPI clock).
  * Includes 2D graphics primitives (points, lines, rectangles, circles) and `12×6` / `16×8` ASCII bitmap fonts (`Fonts.c`).
* **Touch Controller (`XPT2046.c` / `Touch.c`):**
  * Dynamically switches `MSS_SPI1` down to a safe `~1.56 MHz` SAR ADC clock during 3-byte full-duplex touch conversions, then restores the `25 MHz` LCD clock automatically.
  * Double-read median/trimmed-mean filtering (`ERR_RANGE`) with `PENIRQ` release debouncing and 4-point crosshair calibration (`tp_adjust()`).

### Default Arduino Shield Pinout (M2S025 Creative Board)

| Shield Function | Direction | SmartFusion2 Pin | Default Macro in `LIB_Config.h` |
| :--- | :--- | :--- | :--- |
| **SPI Bus (`SCK`/`MOSI`/`MISO`)** | Master | `MSS_SPI1` | `BOARD_LCD_SPI_INSTANCE` (`&g_mss_spi1`) |
| **microSD Chip Select (`SD_CS`)** | Output | `MSS_GPIO_2` | `BOARD_SD_CS_GPIO` (held HIGH) |
| **Touch Chip Select (`TP_CS`)** | Output | `MSS_GPIO_3` | `BOARD_TOUCH_CS_GPIO` (active-low) |
| **LCD Chip Select (`LCD_CS`)** | Output | `MSS_GPIO_4` | `BOARD_LCD_CS_GPIO` (active-low) |
| **LCD Backlight (`LCD_BL`)** | Output | `MSS_GPIO_5` | `BOARD_LCD_BKL_GPIO` (`1` = ON) |
| **LCD Data/Command (`LCD_DC`)** | Output | `MSS_GPIO_6` | `BOARD_LCD_DC_GPIO` (`0` = CMD, `1` = DATA) |
| **Touch Interrupt (`TP_IRQ`)** | Input | `MSS_GPIO_7` | `BOARD_TOUCH_IRQ_GPIO` (active-low) |

---

## Memory Execution Modes

* **eSRAM Debug (`*-esram` presets):** Links code and data directly into SmartFusion2 internal eSRAM (`0x20000000`) for rapid GDB load-and-run iteration without wearing eNVM flash cycles.
* **eNVM Release / XIP (`*-envm` presets):** Links code into embedded Non-Volatile Memory (`0x60000000` / remapped `0x00000000`) for persistent standalone boot on power-up.

## License

Provided for bare-metal firmware development, evaluation, and educational use on Microchip SmartFusion2 SoC FPGA platforms. Refer to individual vendor driver headers in `drivers/` and `middleware/` for applicable copyright notices.