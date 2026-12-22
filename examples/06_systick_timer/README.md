# 06_systick_timer — Cortex-M3 SysTick Timer Example

A bare-metal timing example for SmartFusion2 that configures the ARM Cortex-M3 **SysTick** timer for a 1 ms interrupt, demonstrating non-blocking task scheduling by blinking the onboard LED (`LED0`) every 500 ms and logging uptime over UART every 1000 ms.

## Overview

This example demonstrates:

* Updating `SystemCoreClock` via `SystemCoreClockUpdate()` and configuring a 1 ms SysTick interrupt with `SysTick_Config(SystemCoreClock / 1000u)`.
* Overriding the weak CMSIS `SysTick_Handler()` interrupt vector to maintain a 32-bit millisecond tick counter (`g_systick_ms`).
* Implementing a low-power blocking delay helper (`systick_delay_ms()`) using `__WFI()` (Wait For Interrupt).
* Running multiple non-blocking periodic tasks in the main loop (500 ms LED toggle + 1000 ms UART uptime printout) with wraparound-safe unsigned arithmetic.

## File Structure

| File | Description |
| :--- | :--- |
| `CMakeLists.txt` | Registers the `06_systick_timer` target using the `add_sf2_example(06_systick_timer main.c)` helper. |
| `main.c` | Configures SysTick, implements `SysTick_Handler()`, and runs the non-blocking LED and UART tasks. |

## How It Works

1. **Initialization (`main.c`):**
   * Calls `bsp_init()` to initialize GPIO (`LED0`) and the debug UART (`115200 8N1`).
   * Calls `SystemCoreClockUpdate()` and `SysTick_Config(SystemCoreClock / 1000u)` to trigger `SysTick_Handler()` every **1 ms**.
   * Prints the startup banner with the active `SystemCoreClock` frequency in Hz.
2. **Interrupt Handler (`SysTick_Handler`):**
   * Increments the `volatile uint32_t g_systick_ms` counter once per millisecond.
3. **Non-Blocking Main Loop:**
   * **Every 500 ms:** Toggles `LED0` via `bsp_led_toggle(0)` (1 Hz blink rate: 500 ms ON, 500 ms OFF).
   * **Every 1000 ms:** Prints `Uptime: <ms> ms` to the debug UART.

## Serial Terminal Setup

Connect your **M2S025 Creative Board** USB-UART bridge to your PC and open a serial terminal (PuTTY, Tera Term, `minicom`, or VS Code Serial Monitor) with:

* **Baud Rate:** `115200`
* **Data Bits:** `8`
* **Parity:** `None`
* **Stop Bits:** `1`
* **Flow Control:** `None`

## Building the Example

From the root of the `sf2-sdk` repository, configure a preset for the **M2S025 Creative Board** with `-DDEBUG_APP=06_systick_timer` and build the target.

### M2S025 Creative Board (Debug in eSRAM)

```bash
cmake --preset m2s025-esram -DDEBUG_APP=06_systick_timer
cmake --build build/m2s025-esram --target 06_systick_timer
```

### M2S025 Creative Board (Flash to eNVM)

```bash
cmake --preset m2s025-envm -DDEBUG_APP=06_systick_timer
cmake --build build/m2s025-envm --target 06_systick_timer
```

The build generates `06_systick_timer.elf`, `06_systick_timer.hex`, `06_systick_timer.bin`, and `06_systick_timer.lst` inside `build/<preset>/examples/06_systick_timer/`.

## Running on Hardware (M2S025 Creative Board)

### Option 1: Debug in eSRAM (or eNVM)

1. **Terminal 1 — Start OpenOCD:**
   ```bash
   cmake --build build/m2s025-esram --target openocd
   ```

2. **Terminal 2 — Launch GDB:**

   **Via CMake target** *(requires `-DDEBUG_APP=06_systick_timer` during configure)*:
   ```bash
   cmake --build build/m2s025-esram --target debug
   ```

   **Or directly with `arm-none-eabi-gdb` using the generated `.gdb` script:**
   ```bash
   arm-none-eabi-gdb -q build/m2s025-esram/examples/06_systick_timer/06_systick_timer.elf -x build/m2s025-esram/sf2_esram.gdb
   ```
   *(If debugging an eNVM build, use `build/m2s025-envm/examples/06_systick_timer/06_systick_timer.elf` and `build/m2s025-envm/sf2_envm.gdb` instead.)*

   GDB will connect to OpenOCD, load `06_systick_timer.elf`, and halt at `main`. Type `c` to run.

### Option 2: Flash Permanently to eNVM

```bash
cmake --preset m2s025-envm -DDEBUG_APP=06_systick_timer
cmake --build build/m2s025-envm --target flash-envm
```

## Expected Behavior

1. **LED0** (`MSS_GPIO_0`) on the M2S025 Creative Board blinks steadily at **1 Hz** (500 ms ON / 500 ms OFF).
2. The serial terminal prints the startup banner followed by an uptime update every second:
   ```text
   SmartFusion2 SysTick Timer Example (SystemCoreClock = ... Hz)
   Uptime: 1100 ms
   Uptime: 2100 ms
   Uptime: 3100 ms
   ```