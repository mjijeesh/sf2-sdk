# 07_gpio_irq — MSS GPIO External Interrupt Example

A bare-metal external interrupt example for SmartFusion2 that configures the two onboard user switches connected to **MSS_GPIO_8** and **MSS_GPIO_9** on the **M2S025 Creative Board** as falling-edge interrupt inputs, controlling `LED0` and logging press counts over UART while idling in low-power sleep (`__WFI()`).

## Overview

This example demonstrates:

* Configuring MSS GPIO pins as interrupt-generating inputs (`MSS_GPIO_INPUT_MODE | MSS_GPIO_IRQ_EDGE_NEGATIVE`).
* Overriding the dedicated SmartFusion2 NVIC interrupt handlers (`GPIO8_IRQHandler()` and `GPIO9_IRQHandler()`).
* Keeping Interrupt Service Routines (ISRs) short by setting flags and deferring UART output and LED updates to the main loop.
* Handling mechanical switch bounce by disabling the pin IRQ inside the ISR, waiting briefly in the main loop, clearing any pending bounce flag, and re-enabling the IRQ.
* Using the ARM Cortex-M3 `__WFI()` (Wait For Interrupt) instruction to sleep between switch presses.

## File Structure

| File | Description |
| :--- | :--- |
| `CMakeLists.txt` | Registers the `07_gpio_irq` target using the `add_sf2_example(07_gpio_irq main.c)` helper. |
| `main.c` | Configures `MSS_GPIO_8` and `MSS_GPIO_9` interrupts, implements `GPIO8_IRQHandler` / `GPIO9_IRQHandler`, and runs the event-driven main loop. |

## How It Works

1. **Initialization (`main.c`):**
   * Calls `bsp_init()` to initialize `LED0` (`MSS_GPIO_0`) and the debug UART (`115200 8N1`).
   * Configures `SW1_GPIO` (`MSS_GPIO_8`) and `SW2_GPIO` (`MSS_GPIO_9`) as falling-edge interrupt inputs.
   * Clears any stale pending flags via `MSS_GPIO_clear_irq()` and enables both interrupts via `MSS_GPIO_enable_irq()`.
2. **Interrupt Service Routines (`GPIO8_IRQHandler` / `GPIO9_IRQHandler`):**
   * Immediately disables and clears the corresponding GPIO interrupt to prevent re-entry during switch bounce.
   * Increments the press counter (`g_sw1_count` or `g_sw2_count`) and sets the event flag (`g_sw1_pressed` or `g_sw2_pressed`).
3. **Main Loop & Debouncing:**
   * **SW1 (`MSS_GPIO_8`):** Turns **LED0 ON** (`bsp_led_set(0, 1u)`) and prints the press count over UART.
   * **SW2 (`MSS_GPIO_9`):** Turns **LED0 OFF** (`bsp_led_set(0, 0u)`) and prints the press count over UART.
   * Waits briefly (`delay_cycles(300000u)`), clears any bounce-triggered pending interrupt, re-enables the GPIO IRQ, and executes `__WFI()` to wait for the next event.

> **Note on Switch Polarity & Libero Routing:**
> * If your switches are active-high instead of active-low, change `MSS_GPIO_IRQ_EDGE_NEGATIVE` to `MSS_GPIO_IRQ_EDGE_POSITIVE` in `main.c`.
> * Ensure `MSS_GPIO_8` and `MSS_GPIO_9` are enabled as inputs and routed to the physical switch pins in your Creative Board Libero FPGA design.

## Serial Terminal Setup

Connect your **M2S025 Creative Board** USB-UART bridge to your PC and open a serial terminal (PuTTY, Tera Term, `minicom`, or VS Code Serial Monitor) with:

* **Baud Rate:** `115200`
* **Data Bits:** `8`
* **Parity:** `None`
* **Stop Bits:** `1`
* **Flow Control:** `None`

## Building the Example

From the root of the `sf2-sdk` repository, configure a preset for the **M2S025 Creative Board** with `-DDEBUG_APP=07_gpio_irq` and build the target.

### M2S025 Creative Board (Debug in eSRAM)

```bash
cmake --preset m2s025-esram -DDEBUG_APP=07_gpio_irq
cmake --build build/m2s025-esram --target 07_gpio_irq
```

### M2S025 Creative Board (Flash to eNVM)

```bash
cmake --preset m2s025-envm -DDEBUG_APP=07_gpio_irq
cmake --build build/m2s025-envm --target 07_gpio_irq
```

The build generates `07_gpio_irq.elf`, `07_gpio_irq.hex`, `07_gpio_irq.bin`, and `07_gpio_irq.lst` inside `build/<preset>/examples/07_gpio_irq/`.

## Running on Hardware (M2S025 Creative Board)

### Option 1: Debug in eSRAM (or eNVM)

1. **Terminal 1 — Start OpenOCD:**
   ```bash
   cmake --build build/m2s025-esram --target openocd
   ```

2. **Terminal 2 — Launch GDB:**

   **Via CMake target** *(requires `-DDEBUG_APP=07_gpio_irq` during configure)*:
   ```bash
   cmake --build build/m2s025-esram --target debug
   ```

   **Or directly with `arm-none-eabi-gdb` using the generated `.gdb` script:**
   ```bash
   arm-none-eabi-gdb -q build/m2s025-esram/examples/07_gpio_irq/07_gpio_irq.elf -x build/m2s025-esram/sf2_esram.gdb
   ```
   *(If debugging an eNVM build, use `build/m2s025-envm/examples/07_gpio_irq/07_gpio_irq.elf` and `build/m2s025-envm/sf2_envm.gdb` instead.)*

   GDB will connect to OpenOCD, load `07_gpio_irq.elf`, and halt at `main`. Type `c` to run.

### Option 2: Flash Permanently to eNVM

```bash
cmake --preset m2s025-envm -DDEBUG_APP=07_gpio_irq
cmake --build build/m2s025-envm --target flash-envm
```

## Expected Behavior

Upon boot, the serial terminal displays the startup instructions. Pressing **SW1 (GPIO8)** turns **LED0 ON**, and pressing **SW2 (GPIO9)** turns **LED0 OFF**, with each press logged to the terminal:

```text
SmartFusion2 GPIO External Interrupt Example
  SW1 (GPIO8): Turn LED0 ON
  SW2 (GPIO9): Turn LED0 OFF
SW1 (GPIO8) pressed! Count = 1
SW2 (GPIO9) pressed! Count = 1
SW1 (GPIO8) pressed! Count = 2
```