# 01_blinky — LED Blink Example

A minimal bare-metal "Hello World" application for SmartFusion2 that initializes the Board Support Package (BSP) and continuously toggles the onboard user LED (`LED0`).

## Overview

This example demonstrates:

* Initializing the SmartFusion2 Microcontroller Subsystem (MSS) GPIO peripheral through `bsp_init()`.
* Toggling a board-independent LED using `bsp_led_toggle(0)`.
* Implementing a simple busy-wait delay loop using the CMSIS `__NOP()` intrinsic.

## File Structure

| File | Description |
| :--- | :--- |
| `CMakeLists.txt` | Registers the `01_blinky` target using the `add_sf2_example(01_blinky main.c)` helper. |
| `main.c` | Application entry point containing `delay_cycles()` and the main LED toggle loop. |

## How It Works

1. **Board Initialization (`bsp_init()`):**
   * Initializes the MSS GPIO driver (`MSS_GPIO_init()`).
   * Configures `BOARD_LED0_GPIO` (mapped to `MSS_GPIO_0` in `board_config.h`) as an output (`MSS_GPIO_OUTPUT_MODE`) and sets its initial state to `0` (OFF).
   * Also initializes the debug UART (`115200 8N1`), though it is not used in this example.
2. **Main Loop (`main.c`):**
   * Calls `bsp_led_toggle(0)`, which reads the current output state via `MSS_GPIO_get_outputs()` and writes the inverted state back to `BOARD_LED0_GPIO`.
   * Waits for `1,000,000` `__NOP()` cycles via `delay_cycles(1000000)` before repeating.

## Building the Example

From the root of the `sf2-sdk` repository, configure a preset for your board and build the `01_blinky` target.

### Example: M2S010 Maker Board (eSRAM)

```bash
cmake --preset m2s010-esram
cmake --build build/m2s010-esram --target 01_blinky
```

### Example: M2S025 Creative Board (eNVM)

```bash
cmake --preset m2s025-envm
cmake --build build/m2s025-envm --target 01_blinky
```

The build generates `01_blinky.elf`, `01_blinky.hex`, `01_blinky.bin`, and `01_blinky.lst` inside `build/<preset>/examples/01_blinky/`.

## Running on Hardware

Because `01_blinky` is the default value of `DEBUG_APP` in `cmake/sf2_helpers.cmake`, you do not need to pass `-DDEBUG_APP=01_blinky` explicitly.

### Option 1: Debug in eSRAM (or eNVM)

1. **Terminal 1 — Start OpenOCD:**
   ```bash
   cmake --build build/m2s010-esram --target openocd
   ```

2. **Terminal 2 — Launch GDB:**

   **Via CMake target:**
   ```bash
   cmake --build build/m2s010-esram --target debug
   ```

   **Or directly with `arm-none-eabi-gdb` using the generated `.gdb` script:**
   ```bash
   arm-none-eabi-gdb -q build/m2s010-esram/examples/01_blinky/01_blinky.elf -x build/m2s010-esram/sf2_esram.gdb
   ```
   *(If debugging an eNVM build, use `build/m2s010-envm/examples/01_blinky/01_blinky.elf` and `build/m2s010-envm/sf2_envm.gdb` instead.)*

   GDB will connect to OpenOCD, load `01_blinky.elf`, halt at `main`, and wait for your `continue` (`c`) command.

### Option 2: Flash Permanently to eNVM

```bash
cmake --preset m2s010-envm
cmake --build build/m2s010-envm --target flash-envm
```

## Expected Behavior

Once running, **LED0** (`MSS_GPIO_0`) on your SmartFusion2 board will blink steadily at a fixed interval.