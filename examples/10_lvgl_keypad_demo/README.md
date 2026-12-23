# SmartFusion2 SDK — LVGL v9 & HX8347D Display Integration Guide

This guide explains how graphical user interfaces work on the **Microchip SmartFusion2 M2S025 Creative Board** with the **Waveshare 2.8-inch TFT Touch Shield (`HX8347D` + `XPT2046`)** and **LVGL v9.6.1**. It is written so that engineers with no prior background in LCD controllers or LVGL can understand the hardware-to-pixel pipeline, customize per-application configurations, and build both SDK GUI examples (`09_lvgl_widgets_demo` and `10_lvgl_keypad_demo`).

---

## 1. System Overview & Hardware Constraints

Running a modern GUI library on an FPGA-SoC microcontroller requires balancing memory limits against rendering speed:

* **MCU Core:** Arm Cortex-M3 (`ARMv7-M`, Thumb-2 instruction set) inside the SmartFusion2 MSS.
* **Non-Volatile Flash (eNVM):** `256 KB` (`0x60000000`). Holds all code (`.text`), fonts, widget themes, and constants.
* **Internal SRAM (eSRAM):** `64 KB` (`0x20000000`). Holds the LVGL dynamic heap (`LV_MEM_SIZE`), the partial pixel draw buffer, global variables (`.data`/`.bss`), and the CPU call stack (`4 KB`).
* **Display Panel:** Waveshare 2.8-inch `240 x 320` RGB TFT driven by an **HX8347D** controller over `MSS_SPI1`.
* **Input Options:**
  * **Resistive Touch (`XPT2046`):** Shares `MSS_SPI1` with the LCD using separate chip-select pins.
  * **On-Board Pushbuttons:** Creative Board **`SW2` (`MSS_GPIO_8`, pin `H12`)** and **`SW3` (`MSS_GPIO_9`, pin `H13`)**. *(Note: Physical **`SW1`** on the Creative Board is `DEVRST_N`, the hardware reset switch, not a user GPIO.)*

### Hardware Pin Mapping (`bsp/m2s025_creative/board_config.h`)

| Function | SmartFusion2 Peripheral / Pin | Notes |
| :--- | :--- | :--- |
| **SPI Bus (LCD + Touch)** | `MSS_SPI1` (`MODE3`) | Shared clock/MOSI/MISO; `CLK_DIV=4` for LCD, `CLK_DIV=64` for Touch |
| **LCD Chip Select (`LCD_CS`)** | `MSS_GPIO_4` | Active-Low; selects HX8347D for commands/pixels |
| **LCD Data/Command (`LCD_DC`)** | `MSS_GPIO_6` | `0` = Command register index, `1` = Pixel or parameter data |
| **LCD Backlight (`LCD_BKL`)** | `MSS_GPIO_5` | Active-High backlight enable |
| **Touch Chip Select (`TP_CS`)** | `MSS_GPIO_3` | Active-Low; must stay High (`1`) when touch is unused |
| **Touch Pen Interrupt (`TP_IRQ`)**| `MSS_GPIO_7` | Pulled Low when stylus/finger presses screen |
| **SD Card Chip Select (`SD_CS`)** | `MSS_GPIO_2` | Driven High (`1`) at boot so SD card never drives `SPI1 MISO` |
| **User LEDs (`LED0`, `LED1`)** | `MSS_GPIO_0`, `MSS_GPIO_1` | Controlled interactively from LVGL switches |
| **User Switch `SW2` (Navigate)** | `MSS_GPIO_8` (Pin `H12`) | Short press = Next item, Long press (`>= 650 ms`) = Previous item |
| **User Switch `SW3` (Select)** | `MSS_GPIO_9` (Pin `H13`) | Short press = Select/Toggle, Long press (`>= 650 ms`) = Switch Tab |

---

## 2. How the HX8347D Display Controller Works (No Prior Display Knowledge Needed)

### 2.1 What Is Inside an SPI TFT Display?
The LCD glass itself cannot remember colors; its pixels must be refreshed 60 times per second. Because the SmartFusion2 M2S025 only has `64 KB` of internal SRAM—and a single full screen of `240 x 320` pixels at 16 bits per pixel requires $240 \times 320 \times 2 = 153,600\text{ bytes}$ (`150 KB`)—the microcontroller cannot store a full screen in its own RAM.

Instead, the **HX8347D** chip mounted inside the display module contains its own **Graphic RAM (GRAM)** large enough for all `76,800` pixels. Once the Cortex-M3 sends pixel bytes over SPI into the HX8347D's GRAM, the HX8347D continuously scans that internal memory onto the glass automatically. The MCU only needs to send updates for rectangular regions that actually changed.

### 2.2 Color Representation (`RGB565` and Byte Endianness)
Each pixel is represented in **16-bit `RGB565`** format (`2 bytes` per pixel):
* **Red:** 5 bits (`0..31`)
* **Green:** 6 bits (`0..63` — human eyes are most sensitive to green)
* **Blue:** 5 bits (`0..31`)

$$\text{RGB565 Word (16-bit)} = (\text{R}_{4..0} \ll 11) \mid (\text{G}_{5..0} \ll 5) \mid \text{B}_{4..0}$$

**Why We Swap Bytes Before Sending Over SPI:**
* The Arm Cortex-M3 is **Little-Endian**: a 16-bit color like `0xF800` (pure red) is stored in RAM as `[0x00, 0xF8]` (low byte first, high byte second).
* The HX8347D SPI interface is **Big-Endian**: it expects the high byte (`0xF8`) on the wire first, followed by the low byte (`0x00`).
* If sent unswapped, colors appear corrupted (red becomes blue/green). Our flush callback swaps each pixel's two bytes right before streaming over `MSS_SPI1`.

### 2.3 Commands vs. Pixel Data (The `DC` Pin)
SPI sends raw 8-bit bytes, so the HX8347D uses an extra GPIO wire called **`DC` (Data / Command)** to know what those bytes mean:
1. **`DC = 0` (Command Mode):** The byte selects an internal HX8347D register (for example, `0x22` means *"Write to GRAM"*).
2. **`DC = 1` (Data Mode):** Subsequent bytes are either register configuration values or raw RGB565 pixel colors written sequentially into GRAM.

### 2.4 Rectangular Window Addressing (`lcd_set_window`)
To update a small button at coordinates $(x_1, y_1) \to (x_2, y_2)$ without touching the rest of the screen:
1. `lcd_set_window(x1, y1, x2, y2)` writes the column start/end (`0x02..0x05`) and row start/end (`0x06..0x09`) registers of the HX8347D and selects GRAM write register `0x22`.
2. `lcd_push_pixels(buf, byte_len)` holds `LCD_CS = 0` and `LCD_DC = 1` and streams `byte_len` bytes across `MSS_SPI1`. The HX8347D hardware automatically wraps at `x2` down to the next row until `(x2, y2)` is reached.

---

## 3. How LVGL v9 Integration Works

**LVGL (Light and Versatile Graphics Library)** is an event-driven C GUI engine. LVGL knows *how* to draw arcs, charts, tabs, anti-aliased fonts, and shadows in software, while knowing nothing about SmartFusion2 registers or SPI buses. You connect LVGL to hardware through **three port bridges** located in `middleware/lvgl_port/`:

```
+-------------------------------------------------------------------+
|                   Application UI Code (Examples 09 / 10)          |
|       Tabs, Arcs, Sliders, Charts, Switches, Event Callbacks      |
+-------------------------------------------------------------------+
                                 |
                                 v
+-------------------------------------------------------------------+
|                     LVGL v9.6.1 Core Engine                       |
|   Dirty-Area Tracking  |  SW Rasterizer  |  Timers & Focus Groups |
+-------------------------------------------------------------------+
       ^                         |                         ^
       | 1. Timebase             | 2. Pixel Flush          | 3. User Input
       | (1 ms tick)             | (Partial Strips)        | (Touch / Buttons)
+--------------+         +---------------+         +----------------+
| lvgl_port_   |         | lvgl_port_    |         | lvgl_port_     |
| tick.c       |         | disp.c        |         | indev.c        |
| (SysTick ISR)|         | (9.6 KB Buf)  |         | (XPT2046 +     |
|              |         |               |         |  SW2/SW3 ISR)  |
+--------------+         +---------------+         +----------------+
                                 |                         |
                                 v                         v
                 +-------------------------------+  +--------------+
                 | HX8347D Driver (MSS_SPI1)     |  | MSS_GPIO_8/9 |
                 +-------------------------------+  +--------------+
```

### 3.1 Bridge 1: The Timebase (`lvgl_port_tick.c`)
LVGL needs a millisecond clock to schedule screen refreshes (default every `33 ms` $\approx 30\text{ FPS}$), measure long-press durations, and run periodic UI timers (`lv_timer_create`).
* `lvgl_port_tick_init()` configures the Cortex-M3 `SysTick` hardware timer to interrupt every `1 ms`.
* Inside `SysTick_Handler()`, `lv_tick_inc(1u)` advances LVGL's internal clock by 1 millisecond.

### 3.2 Bridge 2: Partial Buffer Rendering & Display Flush (`lvgl_port_disp.c`)
Because we cannot allocate a `150 KB` full-frame buffer in `64 KB` eSRAM, we configure LVGL in **`LV_DISPLAY_RENDER_MODE_PARTIAL`**:
1. We allocate a static **20-line strip buffer** (`s_draw_buf`, aligned to 8 bytes):
   $$240\text{ px wide} \times 20\text{ lines high} \times 2\text{ bytes/px} = 9,600\text{ bytes} \approx 9.375\text{ KB}$$
2. When a widget changes (e.g., an arc value moves from `60%` to `70%`), LVGL marks only that widget's bounding box as "dirty".
3. On the next `lv_timer_handler()` pass, LVGL divides the dirty area into horizontal chunks that fit inside `9,600 bytes`, renders anti-aliased RGB565 pixels into `s_draw_buf` in eSRAM, and calls `disp_flush_cb(disp, area, px_map)`.
4. `disp_flush_cb()` byte-swaps the rendered pixels into big-endian order, calls `lcd_set_window()` + `lcd_push_pixels()`, and calls `lv_display_flush_ready(disp)` so LVGL can reuse `s_draw_buf` for the next strip.

### 3.3 Bridge 3: Input Devices (`lvgl_port_indev.c`)
LVGL supports multiple simultaneous input devices (`lv_indev_t`):
* **Pointer Device (`LV_INDEV_TYPE_POINTER` — Touch):** Polls `tp_scan(0)` on the XPT2046 touch controller. Critically, `touch_read_cb()` continues reporting the last valid `(x, y)` coordinates when the stylus is lifted (`LV_INDEV_STATE_RELEASED`) so LVGL does not interpret a release as a drag jump to `(0, 0)`.
* **Keypad Device (`LV_INDEV_TYPE_KEYPAD` — `SW2` & `SW3`):**
  * Mechanical tactile switches bounce rapidly between `0` and `1` for `5..25 ms` when pressed.
  * Every `1 ms` inside `SysTick_Handler()`, `lvgl_port_keypad_tick_1ms()` runs an **integrating debounce counter (`35 ms`)** with post-release cooldown and auto-latched boot polarity.
  * **Short Press (`< 650 ms`):** Queues `LV_KEY_NEXT` (`SW2`) to move the sky-blue focus outline forward by 1 widget, or `LV_KEY_ENTER` (`SW3`) to toggle/click the focused widget.
  * **Long Press (`>= 650 ms`):** Queues `LV_KEY_PREV` (`SW2`) to move focus backward, or `LVGL_BTN_EVT_SW3_LONG` (`SW3`) to switch active tabs from anywhere without clicking the focused widget.

### 3.4 The Cooperative Main Loop (`lv_timer_handler`)
LVGL is **not thread-safe** and does all rendering cooperatively inside `lv_timer_handler()` in `main()`:
```c
while (1) {
    uint32_t wait_ms = lv_timer_handler(); /* Renders dirty strips & runs UI timers */
    if (wait_ms > 15u) wait_ms = 15u;
    if (wait_ms == 0u) wait_ms = 1u;
    delay_ms(wait_ms);
}
```

---

## 4. Per-Application Configuration Architecture

In LVGL, `lv_conf.h` is evaluated at **compile time** across nearly 500 `.c` files. If LVGL were compiled once as a global `liblvgl.a`, two examples could not have different widget subsets or heap sizes.

To solve this cleanly, `middleware/CMakeLists.txt` provides `sf2_target_use_lvgl(<app_target> CONFIG_DIR <dir>)`:
* Each LVGL application owns a private `config/` folder containing two headers:
  1. **`config/lv_conf.h`:** Selects `LV_MEM_SIZE` (e.g., `32768`), enabled widgets (`LV_USE_CHART`, `LV_USE_SLIDER`, etc.), fonts (`LV_FONT_MONTSERRAT_14`, `LV_FONT_MONTSERRAT_20`), and `4`-byte memory alignment (`LV_ATTRIBUTE_MEM_ALIGN`).
  2. **`config/lvgl_port_config.h`:** Selects strip height (`LVGL_PORT_BUF_LINES`), touch enable (`LVGL_PORT_USE_TOUCH`), and keypad GPIO parameters (`LVGL_PORT_USE_KEYPAD`, debounce/hold timings).
* CMake compiles a dedicated `<app_target>_lvgl` static library (`EXCLUDE_FROM_ALL`) with `-mcpu=cortex-m3 -mthumb -Os -ffunction-sections -fdata-sections`, placing `<app>/config` first on the include path. Unused widgets and touch drivers are completely stripped at link time via `-Wl,--gc-sections`.

### Comparison of the Two SDK Examples

| Feature | `09_lvgl_widgets_demo` | `10_lvgl_keypad_demo` |
| :--- | :--- | :--- |
| **Target Use Case** | Full hybrid Touch + Hardware Button showcase | Touch-free instrument panel (`SW2`/`SW3` only) |
| **Touch Driver (`XPT2046`)** | Enabled (`LVGL_PORT_USE_TOUCH = 1`, calibration-free) | Compiled out (`LVGL_PORT_USE_TOUCH = 0`) |
| **Button Navigation (`SW2`/`SW3`)** | Enabled (Short/Long press per-tab focus groups) | Enabled (Short/Long press per-tab focus groups) |
| **Tabs** | 3 (`Gauges`, `Controls`, `Chart`) | 2 (`1: Controls`, `2: Gauges`) |
| **Compiled Widgets** | `Tabview`, `Arc`, `Bar`, `LED`, `Slider`, `Switch`, `Checkbox`, `Button`, `Chart`, `Label` | `Tabview`, `Arc`, `Bar`, `LED`, `Switch`, `Checkbox`, `Button`, `Label` (`Chart` & `Slider` stripped) |
| **LVGL Heap (`LV_MEM_SIZE`)** | `32 KB` (`32768` bytes) | `32 KB` (`32768` bytes) |

---

## 5. Step-by-Step Build, Flash, and Verification Instructions

### Prerequisites
1. **Hardware:**
   * Microchip SmartFusion2 **M2S025 Creative Board** programmed with the SDK FPGA design exposing `MSS_UART0`, `MSS_SPI0`, `MSS_SPI1`, and `MSS_GPIO_0..9`.
   * Waveshare **2.8-inch TFT Touch Shield** seated firmly onto the Creative Board's Arduino headers.
   * USB cable connected to the on-board **FlashPro5 / FTDI JTAG + UART** port.
2. **Software:**
   * Microchip **SoftConsole v2021.1** installed at `C:\Microchip\SoftConsole-v2021.1` (provides `arm-none-eabi-gcc` and `openocd`).
   * **CMake 3.21+** and **Ninja** on your system `PATH`.
   * Serial terminal (PuTTY, Tera Term, or VS Code Serial Monitor) opened on the Creative Board COM port at **`115200 8-N-1`**.

---

### Step 1: Verify the Directory Structure
From a PowerShell prompt at the root of `sf2-sdk`, confirm the port and per-app configuration files are in place:

```
sf2-sdk/
├── bsp/
│   ├── bsp.h
│   └── m2s025_creative/
│       ├── board_config.h
│       └── bsp_m2s025_creative.c
├── middleware/
│   ├── CMakeLists.txt
│   ├── lcd_touch/
│   ├── lvgl/
│   └── lvgl_port/
│       ├── include/lvgl_port.h
│       └── src/
│           ├── lvgl_port_disp.c
│           ├── lvgl_port_indev.c
│           └── lvgl_port_tick.c
└── examples/
    ├── CMakeLists.txt
    ├── 09_lvgl_widgets_demo/
    │   ├── CMakeLists.txt
    │   ├── config/
    │   │   ├── lv_conf.h
    │   │   └── lvgl_port_config.h
    │   ├── lvgl_workbench.c
    │   ├── lvgl_workbench.h
    │   └── main.c
    └── 10_lvgl_keypad_demo/
        ├── CMakeLists.txt
        ├── config/
        │   ├── lv_conf.h
        │   └── lvgl_port_config.h
        └── main.c
```

> **Important:** Ensure there is **no** stray `lv_conf.h` sitting in the top-level `sf2-sdk/` root directory so each example strictly uses its own `config/lv_conf.h`.

---

### Step 2: Build and Test `09_lvgl_widgets_demo` (Touch + `SW2`/`SW3` Showcase)

#### 2.1 Configure CMake for Example 09
```powershell
cmake --preset m2s025-envm -DCMAKE_BUILD_TYPE=MinSizeRel -DDEBUG_APP=09_lvgl_widgets_demo
```
**Expected Output:**
```text
-- Configuring done
-- Generating done
-- Build files have been written to: C:/Users/<user>/git/sf2-sdk/build/m2s025-envm
```

#### 2.2 Compile and Link Example 09
```powershell
cmake --build build/m2s025-envm --target 09_lvgl_widgets_demo
```
**Expected Output:**
* All ~484 LVGL sources compile into `lib09_lvgl_widgets_demo_lvgl.a` with zero errors and zero warnings.
* `arm-none-eabi-size` prints the memory footprint summary:
  * `text`: `~195,000 – 215,000` bytes (well under the `262,144`-byte M2S025 eNVM limit).
  * `bss`: `65,376` bytes (normal—the SmartFusion2 linker script expands `.heap` across all unused eSRAM up to the 4 KB stack).

#### 2.3 Flash Example 09 into M2S025 eNVM (`0x60000000`)
```powershell
cmake --build build/m2s025-envm --target flash-envm
```
**Expected Output (OpenOCD Console):**
```text
Info : Cortex-M3 IDCODE = 0x4ba00477
Info : Microsemi SmartFusion2 eNVM - writing ... bytes to address 0x60000000
wrote ... bytes from file .../09_lvgl_widgets_demo.bin
verified ... bytes
shutdown command invoked
```

#### 2.4 Hardware Verification (`09_lvgl_widgets_demo`)
1. **UART Console (`115200 8N1`):**
   ```text
   [LVGL] Starting 09_lvgl_widgets_demo (No Touch Calibration)...
          SW2 (GPIO8): Tap = Next Item  | Hold 650ms = Prev Item
          SW3 (GPIO9): Tap = Select/+10 | Hold 650ms = Next Tab
   ```
2. **LCD Visual Check:**
   * The display boots directly into a dark (`#111827`) 3-tab interface (**`Gauges`**, **`Controls`**, **`Chart`**) with no calibration crosshairs.
   * On **`Gauges`**, the green heartbeat LED blinks once per second, `Uptime` increments (`00:00:01`, `00:00:02`, ...), and the cyan arc gauge + `SPI1 Bus Load` bar sweep smoothly between `10%` and `90%`.
3. **Button & Touch Interaction Check:**
   * **Tap `SW2` (`< 650 ms`):** The sky-blue focus outline steps from the Arc $\to$ `Sweep: AUTO` $\to$ `Controls ->`. UART prints `[KEY] SW2 Short -> Next Item`.
   * **Hold `SW2` (`>= 650 ms`):** Focus steps backward to the previous widget. UART prints `[KEY] SW2 Long  -> Previous Item`.
   * **Tap `SW3` (`< 650 ms`):** Activates the focused item. When focused on the Arc or Slider, each tap pauses auto-sweep and steps the level by `+10%`. On **`Controls`**, toggling `Board LED0` and `Board LED1` lights the physical green LEDs on the Creative Board.
   * **Hold `SW3` (`>= 650 ms`):** Switches immediately to the next tab (`Gauges` $\to$ `Controls` $\to$ `Chart`).
   * **Touchscreen:** Tapping tabs, dragging the arc/slider, and flipping switches also work seamlessly alongside `SW2`/`SW3`, displaying live `Touch (X, Y) [DN]` coordinates on Tab 1.

---

### Step 3: Build and Test `10_lvgl_keypad_demo` (Touch-Free `SW2`/`SW3` UI)

#### 3.1 Configure and Build Example 10
Because each app links against its own `<app>_lvgl` library, you do **not** need to clean the build folder when switching targets:

```powershell
cmake --preset m2s025-envm -DCMAKE_BUILD_TYPE=MinSizeRel -DDEBUG_APP=10_lvgl_keypad_demo
cmake --build build/m2s025-envm --target 10_lvgl_keypad_demo
```
**Expected Output:**
* Compiles `lib10_lvgl_keypad_demo_lvgl.a` with `LV_USE_CHART=0`, `LV_USE_SLIDER=0`, and `LVGL_PORT_USE_TOUCH=0`.
* `arm-none-eabi-size` reports `text` around **`~185,256` bytes** (~75 KB free eNVM headroom) with zero warnings.

#### 3.2 Flash Example 10 into M2S025 eNVM
```powershell
cmake --build build/m2s025-envm --target flash-envm
```

#### 3.3 Hardware Verification (`10_lvgl_keypad_demo`)
1. **UART Console (`115200 8N1`):**
   ```text
   [LVGL] Starting 10_lvgl_keypad_demo (SW1 = Reset, Touch Disabled)
          SW2 (GPIO8): Tap = Next Item   | Hold 650ms = Prev Item
          SW3 (GPIO9): Tap = Select/Tog  | Hold 650ms = Switch Page
   [KEYPAD] Latched idle levels: SW2(GPIO8)=1, SW3(GPIO9)=1
   ```
2. **LCD & Button Check:**
   * Touching the screen has zero effect (`XPT2046` is deselected and excluded from the binary).
   * While holding `SW2` or `SW3`, the top-right status badge shows live hold milliseconds (`[SW2 240ms]`), switching to `[SW2 NEXT]`, `[SW2 PREV]`, `[SW3 SEL]`, or `[SW3 PAGE]` upon trigger.
   * On **`1: Controls`**, use `SW2` + `SW3` to toggle `Board LED0`/`LED1`, cycle `Mode` (`Manual` / `Triangle` / `Pulse`), cycle `Rate` (`100` / `250` / `500` / `1000 ms`), toggle `Alert Over 75%`, and open **`2: Gauges`**.
   * On **`2: Gauges`**, verify the `110 x 110` arc gauge and progress bar render cleanly without band artifacts while stepping `-10%` / `+10%` or running `Triangle` mode, and verify the alert LED turns red above `75%`.

---

## 6. How to Create a New Custom LVGL Application (`11_my_lvgl_app`)

1. Create `examples/11_my_lvgl_app/config/` and copy `lv_conf.h` and `lvgl_port_config.h` from `10_lvgl_keypad_demo/config/`.
2. Customize `config/lv_conf.h` (enable only the fonts and `LV_USE_*` widgets your screen needs; keep `LV_DRAW_BUF_STRIDE_ALIGN 1` and `LV_ATTRIBUTE_MEM_ALIGN __attribute__((aligned(4)))`).
3. Customize `config/lvgl_port_config.h` (`LVGL_PORT_USE_TOUCH` and `LVGL_PORT_USE_KEYPAD`).
4. Add a 3-line `CMakeLists.txt` calling `add_sf2_example(11_my_lvgl_app main.c)` and `sf2_target_use_lvgl(11_my_lvgl_app CONFIG_DIR ${CMAKE_CURRENT_SOURCE_DIR}/config)`.
5. Add `add_subdirectory(11_my_lvgl_app)` to `examples/CMakeLists.txt`.

---

## 7. Troubleshooting Reference

| Symptom | Root Cause | Fix |
| :--- | :--- | :--- |
| **`HardFault_Handler` hit immediately at `lv_init()`** | LVGL library compiled without Cortex-M3 Thumb-2 flags (`ARMv4T` instructions) or unaligned memory pool under `-Os`. | Ensure `<app>_lvgl` links `sf2_cpu_flags` (`-mcpu=cortex-m3 -mthumb`) and `lv_conf.h` defines `LV_ATTRIBUTE_MEM_ALIGN __attribute__((aligned(4)))`. |
| **Screen flashes at boot, then stays black** | Draw buffer `s_draw_buf` is not 4-byte aligned (rejected by `lv_display_set_buffers`) or `SysTick` interrupts are masked. | Keep `__attribute__((aligned(8)))` on `s_draw_buf` and call `SCB->VTOR = (uint32_t)g_pfnVectors; __enable_irq();` at startup. |
| **Arc or large widget shows horizontal band corruption** | `LV_MEM_SIZE` too small (`lv_malloc` fails mid-arc mask allocation) or tab page lacks `LV_OPA_COVER`. | Set `LV_MEM_SIZE` to `32768` in `config/lv_conf.h` and set `LV_OPA_COVER` background opacity on screens and tab pages. |
| **Linker error: `region 'rom' overflowed`** | Building in `-O0` Debug mode without garbage collection or enabling unused LVGL demos/ThorVG. | Configure with `-DCMAKE_BUILD_TYPE=MinSizeRel` and disable unused widgets/fonts in the app's `config/lv_conf.h`. |
| **Pressing `SW1` resets the board** | On the M2S025 Creative Board, `SW1` is wired to `DEVRST_N` (Hardware Reset). | Use **`SW2` (`MSS_GPIO_8`)** and **`SW3` (`MSS_GPIO_9`)** for user input. |