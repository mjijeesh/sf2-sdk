# 08_lcd_touch_demo — Waveshare 2.8" SPI LCD (HX8347D) & Touch (XPT2046) Demo

A bare-metal display benchmark, 4-point touch calibration, and interactive drawing demo for the **Waveshare 2.8" 240×320 Arduino TFT Touch Shield** (**HX8347D** display controller + **XPT2046** resistive touch controller) on the **M2S025 Creative Board**.

## Overview

This example demonstrates:

* Driving an **HX8347D** 16-bit RGB565 display over **MSS_SPI_1** (`MSS_SPI_MODE3`) using hardware GRAM windowing and direct FIFO register streaming (~17+ FPS full-screen clears at 25 MHz SPI clock).
* Sharing a single MSS SPI peripheral safely between a high-speed write-only slave (**HX8347D** at `/4` = 25 MHz) and a low-speed full-duplex SAR ADC slave (**XPT2046** at `/64` = ~1.56 MHz).
* Precision microsecond/millisecond hardware delays via **MSS Timer 1** (`delay.c`) and quantitative frame-rate / throughput benchmarking via **MSS Timer 2** (`lcd_test_suite.c`).
* Filtering resistive touch jitter with 5-sample median/trimmed-mean averaging and back-to-back consistency validation (`ERR_RANGE = 50`).
* 4-point crosshair touch calibration (`tp_adjust()`) with automatic retry capping, 15-second fallback timeout, and live raw ADC diagnostics over UART.

## Hardware & Pin Mapping (M2S025 Creative Board)

Plug the **Waveshare 2.8" TFT Touch Shield** directly onto the **Arduino UNO R3** header of the M2S025 Creative Board. Ensure your Libero FPGA design exposes `MSS_SPI_1` and `MSS_GPIO_2..7` to the Arduino header pins as follows:

| Shield Signal | Arduino Pin | SmartFusion2 Signal | Direction | Description |
| :--- | :--- | :--- | :--- | :--- |
| `SD_CS` | **D5** | `MSS_GPIO_2` | Output | microSD Chip Select (held `HIGH` to disable) |
| `TP_CS` | **D4** | `MSS_GPIO_3` | Output | XPT2046 Touch Chip Select (active-low) |
| `LCD_CS` | **D10** | `MSS_GPIO_4` | Output | HX8347D Display Chip Select (active-low) |
| `LCD_BL` | **D9** | `MSS_GPIO_5` | Output | Backlight Control (`1` = ON, `0` = OFF) |
| `LCD_DC` | **D7** | `MSS_GPIO_6` | Output | HX8347D Data/Command (`0` = Cmd, `1` = Data) |
| `TP_IRQ` | **D3** | `MSS_GPIO_7` | Input | XPT2046 Pen Interrupt (active-low) |
| `MOSI / MISO / SCK` | **D11 / D12 / D13** (or ICSP) | `MSS_SPI_1` | Master | Shared SPI Bus (`MSS_SPI_MODE3`) |

> **Custom Board Overrides:** All pin and SPI peripheral mappings default to the M2S025 Creative Board inside `middleware/lcd_touch/include/LIB_Config.h` and can be overridden per board in `bsp/<board>/board_config.h` via `BOARD_LCD_*` and `BOARD_TOUCH_*` macros.

## File Structure

### Middleware (`middleware/lcd_touch/`)

| File | Description |
| :--- | :--- |
| `CMakeLists.txt` | Builds the `lcd_touch` static library and links `sf2_bsp`, `sf2_drivers`, and `libm`. |
| `include/LIB_Config.h` | Board pin defaults, GPIO bit-control macros, and dual-speed SPI configuration macros. |
| `include/HX8347D.h` / `src/HX8347D.c` | HX8347D initialization, Gamma 2.2 setup, GRAM windowing, 2D primitives, text rendering, and `lcd_shield_bus_init()`. |
| `include/SPI.h` / `src/SPI.c` | Register-level MSS SPI TX FIFO bulk pixel/color streaming (`spi_write_buffer`, `spi_write_color_repeat`). |
| `include/XPT2046.h` / `src/XPT2046.c` | 3-byte full-duplex XPT2046 ADC driver with clock-rate switching, outlier rejection, and double-read filtering. |
| `include/Touch.h` / `src/Touch.c` | 4-point calibration engine (`tp_adjust`) and interactive Touch Paint toolbar (`tp_dialog`, `tp_draw_board`). |
| `include/Fonts.h` / `src/Fonts.c` | Embedded `12×6` and `16×8` ASCII bitmap fonts. |
| `include/delay.h` / `src/delay.c` | Hardware-timed `delay_us()` and `delay_ms()` backed by 32-bit `MSS_TIM1`. |

### Example Application (`examples/08_lcd_touch_demo/`)

| File | Description |
| :--- | :--- |
| `CMakeLists.txt` | Registers the `08_lcd_touch_demo` target and links the `lcd_touch` middleware library. |
| `lcd_test_suite.h` / `lcd_test_suite.c` | 5-stage visual diagnostic suite (SMPTE color bars, RGB bit gradients, alignment grid + 1 px border, checkerboard stress test, and `MSS_TIM2` FPS/throughput benchmark). |
| `main.c` | Initializes BSP + LCD/Touch middleware, runs diagnostics, executes touch calibration, logs calibration factors over UART, and launches the drawing canvas. |

## Building the Example

From the root of the `sf2-sdk` repository, configure the **M2S025 Creative Board** preset with `-DDEBUG_APP=08_lcd_touch_demo` and build:

### M2S025 Creative Board (Debug in eSRAM)

```powershell
cmake --preset m2s025-esram -DDEBUG_APP=08_lcd_touch_demo
cmake --build build/m2s025-esram --target 08_lcd_touch_demo
```

### M2S025 Creative Board (Flash to eNVM)

```powershell
cmake --preset m2s025-envm -DDEBUG_APP=08_lcd_touch_demo
cmake --build build/m2s025-envm --target 08_lcd_touch_demo
```

> **Note:** If you previously configured the build directory for a different board preset, clear `build/m2s025-esram` before re-configuring so `BOARD_NAME` and clock frequencies match the M2S025 Creative Board.

## Running on Hardware

1. **Open a Serial Terminal** connected to the Creative Board USB-UART port at **`115200 8N1`**.
2. **Terminal 1 — Start OpenOCD:**
   ```powershell
   cmake --build build/m2s025-esram --target openocd
   ```
3. **Terminal 2 — Launch GDB:**
   ```powershell
   cmake --build build/m2s025-esram --target debug
   ```
   *(Or flash permanently to eNVM using `cmake --build build/m2s025-envm --target flash-envm`.)*

## Expected Behavior

1. **Visual Diagnostic & Benchmark Suite (~7 seconds):**
   * Cycles through **8-Bar Color Bars**, **R/G/B Smooth Bit Gradients**, **20 px Alignment Grid & 1 px White Perimeter**, **16×16 Checkerboard SPI Stress**, and **Quantitative Benchmark Results** on screen while logging timing metrics over UART:
     ```text
     **********************************************************************
     ************ SmartFusion2 SDK - SPI LCD & Touch Demo *****************
     **********************************************************************
      Target Board : m2s025_creative

     [LCD TEST] Starting LCD interface diagnostic suite...
     [LCD BENCH] Clear=58441 us (17.1 FPS, 2628 KB/s) | 50xRect=140276 us
     [LCD TEST] Diagnostics complete. Launching touch calibration...
     ```
2. **4-Point Touch Calibration:**
   * Tap each red crosshair in the 4 corners using a stylus. Raw `(X, Y)` ADC values and distance ratios are printed live over UART.
   * If left untouched for **15 seconds** (or after **2 failed attempts** due to hardware/ribbon issues), calibration automatically exits and loads default portrait scale factors so the application never hangs.
3. **Interactive Drawing Canvas:**
   * Features a top 28 px toolbar with **Red**, **Green**, **Blue**, and **Black** color swatches plus **`CAL`** (re-calibrate) and **`CLR`** (clear canvas) buttons.

## Troubleshooting Touch Hardware

* **One axis stuck near `2000–2047` across opposite corners (`d1/d2 < 100`):** Indicates an open circuit on the 4-wire resistive touch FPC ribbon tail (for example, an open `X-` trace or cold solder joint between the glass overlay's 4-pin flex tail and pin 14 `XN` of the XPT2046 IC). With board power disconnected, measure resistance across the two pairs of touch FPC pads on the back of the shield—both `X+/X-` and `Y+/Y-` pairs should measure roughly `250 Ω – 900 Ω`.
* **No touch response (`PENIRQ` never triggers):** Verify `BOARD_TOUCH_IRQ_GPIO` (`MSS_GPIO_7` / Arduino `D3`) is configured as an input in your Libero FPGA design.