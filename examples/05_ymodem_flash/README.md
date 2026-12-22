# 05_ymodem_flash — YMODEM File Loader (SPI Flash & eSRAM)

A bare-metal YMODEM receiver application for SmartFusion2 that lets you transfer binary files from your host PC over UART directly into either the onboard **SPI NOR Flash** or a **32 KB eSRAM buffer**.

## Overview

This example demonstrates:

* Combining the `spi_flash` and `ymodem` middleware libraries on SmartFusion2.
* Receiving files over UART using the YMODEM protocol (`ymodem_receive()`) with header validation (`on_ymodem_header`) and streaming packet callbacks (`on_ymodem_data`).
* Erasing and programming SPI Flash on-the-fly as packets arrive, or storing files directly into a 32 KB eSRAM buffer (`g_ram_buf`).
* Providing visual transfer progress by toggling `LED0` on each packet and verifying the transfer by printing a 32-byte hex preview upon completion.

## File Structure

| File | Description |
| :--- | :--- |
| `CMakeLists.txt` | Registers `05_ymodem_flash` (`main.c`, `cli.c`) using `add_sf2_example()` and links it against the `spi_flash` and `ymodem` middleware libraries. |
| `main.c` | Initializes BSP, UART, and SPI Flash; implements the `ymodem> ` command prompt, YMODEM header/data callbacks, and hex preview verification. |
| `cli.c` / `cli.h` | Shared SPI Flash CLI module compiled with the target. |

## How It Works

1. **Initialization (`main.c`):**
   * Calls `bsp_init()` and retrieves the debug UART (`115200 8N1`).
   * Calls `spi_flash_init(bsp_get_flash_spi(), bsp_get_flash_ss())` to probe the onboard SPI Flash and sets **LED0** ON if detected.
   * Prints the startup banner, detected flash details, and available commands, then enters the `ymodem> ` prompt loop.
2. **Header Validation (`on_ymodem_header`):**
   * For `rxflash`: verifies the flash is ready and that `base_addr + file_size` fits within the chip's total capacity.
   * For `rxram`: verifies `file_size` does not exceed the 32 KB `g_ram_buf` limit (`32768` bytes).
3. **Streaming Data (`on_ymodem_data`):**
   * For `rxflash`: erases blocks on-the-fly as the write pointer advances, writes each incoming chunk via `spi_flash_write()`, and toggles `LED0`.
   * For `rxram`: copies incoming chunks into `g_ram_buf` and toggles `LED0`.
4. **Completion & Verification (`start_transfer`):**
   * Waits briefly so the host terminal can close its YMODEM progress dialog cleanly.
   * On `YMODEM_OK`, turns `LED0` ON, prints the received filename and byte count, and dumps the first 32 bytes in hex from SPI Flash or eSRAM.
   * On error, turns `LED0` OFF and prints the YMODEM error code.

## CLI Commands Reference

| Command | Description |
| :--- | :--- |
| `rxflash [hex_addr]` | Starts a YMODEM receive session targeting SPI Flash at `<hex_addr>` (defaults to `0x000000`). |
| `rxram` | Starts a YMODEM receive session targeting the 32 KB eSRAM buffer (`g_ram_buf`). |

## Serial Terminal & YMODEM Setup

Connect your SmartFusion2 board's USB-UART bridge to your PC and open a serial terminal that supports **YMODEM** (such as **Tera Term**, **ExtraPuTTY**, or `minicom` with `lrzsz`):

* **Baud Rate:** `115200`
* **Data Bits:** `8`
* **Parity:** `None`
* **Stop Bits:** `1`
* **Flow Control:** `None`

**Sending a File (e.g., in Tera Term):**
1. At the `ymodem> ` prompt, type `rxflash 0` (or `rxram`) and press **Enter**.
2. Once the board prints `Ready for YMODEM transfer...`, open **File → Transfer → YMODEM → Send...** in Tera Term and select your file.
3. *(To abort a waiting transfer, press `Ctrl+X` twice.)*

## Building the Example

From the root of the `sf2-sdk` repository, configure a preset for your board with `-DDEBUG_APP=05_ymodem_flash` and build the target.

### Example: M2S010 Maker Board (eSRAM)

```bash
cmake --preset m2s010-esram -DDEBUG_APP=05_ymodem_flash
cmake --build build/m2s010-esram --target 05_ymodem_flash
```

### Example: M2S025 Creative Board (eNVM)

```bash
cmake --preset m2s025-envm -DDEBUG_APP=05_ymodem_flash
cmake --build build/m2s025-envm --target 05_ymodem_flash
```

The build generates `05_ymodem_flash.elf`, `05_ymodem_flash.hex`, `05_ymodem_flash.bin`, and `05_ymodem_flash.lst` inside `build/<preset>/examples/05_ymodem_flash/`.

## Running on Hardware

### Option 1: Debug in eSRAM (or eNVM)

1. **Terminal 1 — Start OpenOCD:**
   ```bash
   cmake --build build/m2s010-esram --target openocd
   ```

2. **Terminal 2 — Launch GDB:**

   **Via CMake target** *(requires `-DDEBUG_APP=05_ymodem_flash` during configure)*:
   ```bash
   cmake --build build/m2s010-esram --target debug
   ```

   **Or directly with `arm-none-eabi-gdb` using the generated `.gdb` script:**
   ```bash
   arm-none-eabi-gdb -q build/m2s010-esram/examples/05_ymodem_flash/05_ymodem_flash.elf -x build/m2s010-esram/sf2_esram.gdb
   ```
   *(If debugging an eNVM build, use `build/m2s010-envm/examples/05_ymodem_flash/05_ymodem_flash.elf` and `build/m2s010-envm/sf2_envm.gdb` instead.)*

   GDB will connect to OpenOCD, load `05_ymodem_flash.elf`, and halt at `main`. Type `c` to run.

### Option 2: Flash Permanently to eNVM

```bash
cmake --preset m2s010-envm -DDEBUG_APP=05_ymodem_flash
cmake --build build/m2s010-envm --target flash-envm
```

## Expected Behavior

Upon boot, the terminal displays the YMODEM loader banner and prompt. After running `rxflash` or `rxram` and sending a file via YMODEM, **LED0** blinks during transfer and stays ON upon completion, followed by a hex preview of the received data:

```text
========================================
 SmartFusion2 YMODEM File Loader
========================================
Flash detected: ... (... MB)
Commands:
  rxflash [hex_addr]  - Receive file via YMODEM into SPI flash (default 0x0)
  rxram               - Receive file via YMODEM into 32KB eSRAM buffer

ymodem> rxram
Ready for YMODEM transfer to eSRAM (0x000000)...
Start 'Send -> YMODEM' in your terminal (Ctrl+X twice to cancel).

SUCCESS: Received 'test.bin' (1024 bytes)
First 32 bytes: 00 01 02 03 ...

ymodem>
```