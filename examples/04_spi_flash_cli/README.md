# 04_spi_flash_cli — Interactive SPI Flash CLI Example

An interactive UART command-line interface (CLI) for SmartFusion2 that detects the onboard SPI NOR Flash chip via the `spi_flash` middleware and lets you inspect, read, write, erase, unlock, and test flash memory over a serial terminal.

## Overview

This example demonstrates:

* Initializing the `spi_flash` middleware using board-specific SPI and slave-select handles (`bsp_get_flash_spi()`, `bsp_get_flash_ss()`).
* Building a polled UART line-editing CLI (`cli_init()`, `cli_poll()`, `cli_exec()`) with backspace support and command parsing.
* Performing common SPI NOR Flash operations: JEDEC ID detection, status register reads, global block unlock, hex/ASCII dumps, ASCII & raw hex programming, 4 KB sector erase, full chip erase, and automated read/write verification.
* Exposing debugger-visible global status variables (`g_last_mfr`, `g_last_type`, `g_last_cap`, `g_last_status`, `g_last_verify_ok`) for easy inspection in GDB.

## File Structure

| File | Description |
| :--- | :--- |
| `CMakeLists.txt` | Registers `04_spi_flash_cli` (`main.c`, `cli.c`) using `add_sf2_example()` and links it against the `spi_flash` middleware library. |
| `main.c` | Initializes BSP, CLI, and SPI Flash; sets `LED0` based on detection; runs `id` (or `help` on failure); and polls the CLI in a loop. |
| `cli.h` | Public interface declaring `cli_init()`, `cli_poll()`, and `cli_exec()`. |
| `cli.c` | Implements UART I/O helpers, hex/ASCII dump formatting, line editing (`flash> ` prompt), and all flash CLI commands. |

## How It Works

1. **Initialization (`main.c`):**
   * Calls `bsp_init()` and `cli_init()` to bring up the debug UART (`115200 8N1`) and print the startup banner.
   * Calls `spi_flash_init(bsp_get_flash_spi(), bsp_get_flash_ss())` to probe the onboard SPI Flash.
   * Sets **LED0** (`MSS_GPIO_0`) **ON** if a supported flash chip is detected, or **OFF** otherwise.
   * Automatically executes `id` if the flash was detected (or `help` if not).
2. **Interactive Loop (`cli_poll()`):**
   * Polls `MSS_UART_get_rx()` for incoming characters, echoes printable ASCII characters, supports backspace (`\b` / `0x7F`), and executes commands on Enter (`\r` or `\n`).
   * Displays the `flash> ` prompt after each command.

## CLI Commands Reference

| Command | Description |
| :--- | :--- |
| `help` | Lists all available CLI commands. |
| `id` \| `info` | Prints detected flash vendor, part name, JEDEC ID, capacity (MB), and status register (`SR`). |
| `status` | Reads and prints the SPI Flash status register (`SR`). |
| `unlock` | Performs a global block-protection unlock and prints the updated status register. |
| `read <hex_addr> [len]` | Dumps `1..256` bytes (default `64`) starting at `<hex_addr>` in hex + ASCII format. |
| `write <hex_addr> <text>` | Programs an ASCII string (including its null terminator) at `<hex_addr>`. |
| `hexwrite <hex_addr> <b0> [b1 ...]` | Programs up to 64 raw hex bytes (e.g., `hexwrite 0 DE AD BE EF`). |
| `erase <hex_addr>` | Erases the 4 KB sector containing `<hex_addr>`. |
| `chiperase` | Erases the entire SPI Flash chip. |
| `test [hex_addr]` | Erases the 4 KB sector at `<hex_addr>` (default `0x0`), writes a 256-byte pattern, reads it back, verifies it, and updates `LED0` (`PASS` = ON, `FAIL` = OFF). |

## Serial Terminal Setup

Connect your SmartFusion2 board's USB-UART bridge to your PC and open a serial terminal (PuTTY, Tera Term, `minicom`, or VS Code Serial Monitor) with:

* **Baud Rate:** `115200`
* **Data Bits:** `8`
* **Parity:** `None`
* **Stop Bits:** `1`
* **Flow Control:** `None`

## Building the Example

From the root of the `sf2-sdk` repository, configure a preset for your board with `-DDEBUG_APP=04_spi_flash_cli` and build the target.

### Example: M2S010 Maker Board (eSRAM)

```bash
cmake --preset m2s010-esram -DDEBUG_APP=04_spi_flash_cli
cmake --build build/m2s010-esram --target 04_spi_flash_cli
```

### Example: M2S025 Creative Board (eNVM)

```bash
cmake --preset m2s025-envm -DDEBUG_APP=04_spi_flash_cli
cmake --build build/m2s025-envm --target 04_spi_flash_cli
```

The build generates `04_spi_flash_cli.elf`, `04_spi_flash_cli.hex`, `04_spi_flash_cli.bin`, and `04_spi_flash_cli.lst` inside `build/<preset>/examples/04_spi_flash_cli/`.

## Running on Hardware

### Option 1: Debug in eSRAM (or eNVM)

1. **Terminal 1 — Start OpenOCD:**
   ```bash
   cmake --build build/m2s010-esram --target openocd
   ```

2. **Terminal 2 — Launch GDB:**

   **Via CMake target** *(requires `-DDEBUG_APP=04_spi_flash_cli` during configure)*:
   ```bash
   cmake --build build/m2s010-esram --target debug
   ```

   **Or directly with `arm-none-eabi-gdb` using the generated `.gdb` script:**
   ```bash
   arm-none-eabi-gdb -q build/m2s010-esram/examples/04_spi_flash_cli/04_spi_flash_cli.elf -x build/m2s010-esram/sf2_esram.gdb
   ```
   *(If debugging an eNVM build, use `build/m2s010-envm/examples/04_spi_flash_cli/04_spi_flash_cli.elf` and `build/m2s010-envm/sf2_envm.gdb` instead.)*

   GDB will connect to OpenOCD, load `04_spi_flash_cli.elf`, and halt at `main`. Type `c` to run.

### Option 2: Flash Permanently to eNVM

```bash
cmake --preset m2s010-envm -DDEBUG_APP=04_spi_flash_cli
cmake --build build/m2s010-envm --target flash-envm
```

## Expected Behavior

Upon boot, **LED0** turns ON (when the flash is detected) and the serial terminal displays the startup banner and detected flash details:

```text
M2S Generic SPI Flash CLI ready (type 'help')
vendor=... part=... jedec=0x..:0x..:0x.. size=..MB sr=0x00
flash> test 0
test @ 0x000000: PASS
flash> read 0 32
0x000000: A5 A6 A3 A0 AD AE AB A8 B5 B6 B3 B0 BD BE BB B8  |................|
0x000010: 95 96 93 90 9D 9E 9B 98 85 86 83 80 8D 8E 8B 88  |................|
flash>
```