# 03_spi_loopback — MSS SPI Master Transfer Example

A bare-metal SPI master example for SmartFusion2 that initializes the user MSS SPI peripheral, performs a 4-byte command/response block transfer (sending the standard `0x9F` JEDEC Read ID command), and indicates whether a non-zero response was received using the onboard LED (`LED0`).

## Overview

This example demonstrates:

* Initializing the SmartFusion2 Microcontroller Subsystem (MSS) SPI peripheral in **Master Mode** (`MSS_SPI_init()`, `MSS_SPI_configure_master_mode()`).
* Retrieving the board-specific user SPI instance via `bsp_get_user_spi()`.
* Manually asserting and de-asserting the slave select line (`MSS_SPI_set_slave_select()` / `MSS_SPI_clear_slave_select()`).
* Performing a polled block transfer using `MSS_SPI_transfer_block()`.
* Displaying a pass/response status on `LED0` using `bsp_led_set()`.

## File Structure

| File | Description |
| :--- | :--- |
| `CMakeLists.txt` | Registers the `03_spi_loopback` target using the `add_sf2_example(03_spi_loopback main.c)` helper. |
| `main.c` | Configures MSS SPI in master mode, executes a block transfer, and updates `LED0` based on `rx_data[1]`. |

## How It Works

1. **Board & SPI Initialization (`main.c`):**
   * Calls `bsp_init()` to initialize GPIO (`LED0`) and the debug UART.
   * Retrieves the user SPI instance via `bsp_get_user_spi()` (mapped to `BOARD_USER_SPI`, e.g., `&g_mss_spi0`).
   * Initializes the SPI controller (`MSS_SPI_init(spi)`) and configures it as a master with:
     * **Slave Select:** `MSS_SPI_SLAVE_0`
     * **Protocol Mode:** `MSS_SPI_MODE0` (CPOL = 0, CPHA = 0)
     * **Clock Divider:** `8`
     * **Frame Size:** `8` bits
2. **SPI Block Transfer:**
   * Prepares `tx_data[4] = {0x9F, 0x00, 0x00, 0x00}` (standard SPI Flash JEDEC ID command) and an empty `rx_data[4]` buffer.
   * Asserts `MSS_SPI_SLAVE_0`, calls `MSS_SPI_transfer_block(spi, tx_data, 4, rx_data, 4)`, and de-asserts `MSS_SPI_SLAVE_0`.
3. **Status Indication:**
   * Enters an infinite loop calling `bsp_led_set(0, rx_data[1] != 0x00);`, turning **LED0 ON** if the second received byte is non-zero, or keeping it **OFF** if it is `0x00`.

## Hardware Setup

* Ensure your board's `BOARD_USER_SPI` (`MSS_SPI_0`, `MSS_SPI_SLAVE_0`) is connected to an onboard SPI Flash device (or an external SPI slave that responds to `0x9F`).
* *(Note: If you are inspecting `rx_data` in GDB without a flash chip attached, you can wire **MOSI to MISO** for a physical loopback test and inspect the received buffer directly in the debugger.)*

## Building the Example

From the root of the `sf2-sdk` repository, configure a preset for your board with `-DDEBUG_APP=03_spi_loopback` and build the target.

### Example: M2S010 Maker Board (eSRAM)

```bash
cmake --preset m2s010-esram -DDEBUG_APP=03_spi_loopback
cmake --build build/m2s010-esram --target 03_spi_loopback
```

### Example: M2S025 Creative Board (eNVM)

```bash
cmake --preset m2s025-envm -DDEBUG_APP=03_spi_loopback
cmake --build build/m2s025-envm --target 03_spi_loopback
```

The build generates `03_spi_loopback.elf`, `03_spi_loopback.hex`, `03_spi_loopback.bin`, and `03_spi_loopback.lst` inside `build/<preset>/examples/03_spi_loopback/`.

## Running on Hardware

### Option 1: Debug in eSRAM (or eNVM)

1. **Terminal 1 — Start OpenOCD:**
   ```bash
   cmake --build build/m2s010-esram --target openocd
   ```

2. **Terminal 2 — Launch GDB:**

   **Via CMake target** *(requires `-DDEBUG_APP=03_spi_loopback` during configure)*:
   ```bash
   cmake --build build/m2s010-esram --target debug
   ```

   **Or directly with `arm-none-eabi-gdb` using the generated `.gdb` script:**
   ```bash
   arm-none-eabi-gdb -q build/m2s010-esram/examples/03_spi_loopback/03_spi_loopback.elf -x build/m2s010-esram/sf2_esram.gdb
   ```
   *(If debugging an eNVM build, use `build/m2s010-envm/examples/03_spi_loopback/03_spi_loopback.elf` and `build/m2s010-envm/sf2_envm.gdb` instead.)*

   GDB will connect to OpenOCD, load `03_spi_loopback.elf`, halt at `main`, and allow you to step through the SPI transfer and inspect `rx_data` (e.g., `p/x rx_data`).

### Option 2: Flash Permanently to eNVM

```bash
cmake --preset m2s010-envm -DDEBUG_APP=03_spi_loopback
cmake --build build/m2s010-envm --target flash-envm
```

## Expected Behavior

* **LED0 ON:** `rx_data[1]` is non-zero (a valid non-zero byte was received from the SPI slave).
* **LED0 OFF:** `rx_data[1]` is `0x00` (no response or zero byte received on MISO).