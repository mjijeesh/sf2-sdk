# 02_uart_hello — UART Banner & Echo Example

A bare-metal serial communication example for SmartFusion2 that initializes the onboard debug MMUART, prints a startup banner, and echoes back any characters received while toggling the user LED.

## Overview

This example demonstrates:

* Initializing the SmartFusion2 Microcontroller Subsystem (MSS) MMUART and GPIO peripherals via `bsp_init()`.
* Retrieving the board-specific debug UART instance with `bsp_get_debug_uart()`.
* Transmitting data using polled mode (`MSS_UART_polled_tx()`).
* Polling for incoming serial bytes (`MSS_UART_get_rx()`), echoing them back, and providing visual feedback by toggling `LED0` (`bsp_led_toggle(0)`).

## File Structure

| File | Description |
| :--- | :--- |
| `CMakeLists.txt` | Registers the `02_uart_hello` target using the `add_sf2_example(02_uart_hello main.c)` helper. |
| `main.c` | Application entry point that transmits the startup message and runs the echo loop. |

## How It Works

1. **Board Initialization (`bsp_init()`):**
   * Initializes `BOARD_DEBUG_UART` (e.g., `&g_mss_uart0`) at **115200 baud, 8 data bits, No parity, 1 stop bit (115200 8N1)**.
   * Initializes `BOARD_LED0_GPIO` (`MSS_GPIO_0`) as an output and sets it to OFF.
2. **Startup Banner (`main.c`):**
   * Calls `bsp_get_debug_uart()` to obtain the active `mss_uart_instance_t*`.
   * Sends `"SmartFusion2 SDK: MMUART Ready!\r\n"` via `MSS_UART_polled_tx()`.
3. **Echo Loop (`main.c`):**
   * Continuously polls `MSS_UART_get_rx(uart, rx_buf, 1)`.
   * Whenever a character is received, it immediately echoes the byte back using `MSS_UART_polled_tx()` and toggles `LED0` with `bsp_led_toggle(0)`.

## Serial Terminal Setup

Connect your SmartFusion2 board's USB-UART bridge to your PC and open a serial terminal (such as PuTTY, Tera Term, `minicom`, or VS Code Serial Monitor) with the following settings:

* **Baud Rate:** `115200`
* **Data Bits:** `8`
* **Parity:** `None`
* **Stop Bits:** `1`
* **Flow Control:** `None`

## Building the Example

From the root of the `sf2-sdk` repository, configure a preset for your board and build the `02_uart_hello` target. Since `01_blinky` is the default `DEBUG_APP`, pass `-DDEBUG_APP=02_uart_hello` if you plan to use the `debug` or `flash-envm` targets.

### Example: M2S010 Maker Board (eSRAM)

```bash
cmake --preset m2s010-esram -DDEBUG_APP=02_uart_hello
cmake --build build/m2s010-esram --target 02_uart_hello
```

### Example: M2S025 Creative Board (eNVM)

```bash
cmake --preset m2s025-envm -DDEBUG_APP=02_uart_hello
cmake --build build/m2s025-envm --target 02_uart_hello
```

The build generates `02_uart_hello.elf`, `02_uart_hello.hex`, `02_uart_hello.bin`, and `02_uart_hello.lst` inside `build/<preset>/examples/02_uart_hello/`.

## Running on Hardware

### Option 1: Debug in eSRAM (or eNVM)

1. **Terminal 1 — Start OpenOCD:**
   ```bash
   cmake --build build/m2s010-esram --target openocd
   ```

2. **Terminal 2 — Launch GDB:**

   **Via CMake target** *(requires `-DDEBUG_APP=02_uart_hello` during configure)*:
   ```bash
   cmake --build build/m2s010-esram --target debug
   ```

   **Or directly with `arm-none-eabi-gdb` using the generated `.gdb` script:**
   ```bash
   arm-none-eabi-gdb -q build/m2s010-esram/examples/02_uart_hello/02_uart_hello.elf -x build/m2s010-esram/sf2_esram.gdb
   ```
   *(If debugging an eNVM build, use `build/m2s010-envm/examples/02_uart_hello/02_uart_hello.elf` and `build/m2s010-envm/sf2_envm.gdb` instead.)*

   GDB will connect to OpenOCD, load `02_uart_hello.elf`, halt at `main`, and wait for your `continue` (`c`) command.

### Option 2: Flash Permanently to eNVM

```bash
cmake --preset m2s010-envm -DDEBUG_APP=02_uart_hello
cmake --build build/m2s010-envm --target flash-envm
```

## Expected Behavior

1. Immediately upon starting, the serial terminal displays:
   ```text
   SmartFusion2 SDK: MMUART Ready!
   ```
2. Typing any character in the terminal echoes that character back to the screen and toggles **LED0** (`MSS_GPIO_0`) on the board.