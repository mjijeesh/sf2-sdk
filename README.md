# SmartFusion2 SDK (`sf2-sdk`) User Guide

This guide provides step-by-step instructions for configuring `sf2-sdk`, generating the FPGA design with Libero SoC, building and flashing the example applications, understanding the CMake build system, and using essential CMake commands.

---

## 1. Step-by-Step Guide: Using `sf2-sdk`

### Step 1: Verify Your Toolchain Paths
Before configuring, confirm that your local installation paths match the defaults in the toolchain files, or prepare to override them on the command line:
* **ARM GCC & OpenOCD (`cmake/arm-none-eabi.cmake`):** Defaults to `C:/Microchip/SoftConsole-v2021.1/arm-none-eabi-gcc/bin` and `C:/Microchip/SoftConsole-v2021.1/openocd/bin`.
* **Libero SoC (`cmake/microchip_tools.cmake`):** Defaults to `C:/Microchip/Libero_SoC_2025.2/Libero_SoC/Designer/bin`.

### Step 2: Configure the Project with a Preset
Run `cmake --preset <preset-name>` from the root of the repository to generate the build directory. Choose your preset based on your board and whether you want to debug in volatile **eSRAM** or flash to non-volatile **eNVM**:

| Preset Name | Board | Memory Target | Build Directory |
| :--- | :--- | :--- | :--- |
| `m2s010-esram` | M2S010 Maker Board | eSRAM (Debug) | `build/m2s010-esram` |
| `m2s010-envm` | M2S010 Maker Board | eNVM (Flash) | `build/m2s010-envm` |
| `m2s090-esram` | M2S090 Eval Kit | eSRAM (Debug) | `build/m2s090-esram` |
| `m2s090-envm` | M2S090 Eval Kit | eNVM (Flash) | `build/m2s090-envm` |
| `m2s025-esram` | M2S025 Creative Board | eSRAM (Debug) | `build/m2s025-esram` |
| `m2s025-envm` | M2S025 Creative Board | eNVM (Flash) | `build/m2s025-envm` |

**Example (M2S010 Maker Board, eSRAM):**
```bash
cmake --preset m2s010-esram
```
*(If your tools are in different folders, pass `-DTOOLCHAIN_DIR="..."`, `-DOPENOCD_DIR="..."`, or `-DLIBERO_DIR="..."` to this command.)*

---

### Step 3: Build the FPGA Design
Once configured, run the `fpga-gen` target to invoke Libero SoC in batch mode using your board's TCL script:

```bash
cmake --build build/m2s010-esram --target fpga-gen
```

* **What this does:** Creates `build/<preset>/fpga_project` and executes `libero SCRIPT:<BOARD_FPGA_TCL> SCRIPT_ARGS:<work_dir>`.
* **Requirement:** The `fpga-gen` target is only registered if `LIBERO_EXE` is found and your board's `BOARD_FPGA_TCL` file exists.

---

### Step 4: Build the Examples
You can build all five examples at once, or build a single example individually.

**Build all examples:**
```bash
cmake --build build/m2s010-esram
```

**Build a specific example:**
```bash
cmake --build build/m2s010-esram --target 01_blinky
cmake --build build/m2s010-esram --target 02_uart_hello
cmake --build build/m2s010-esram --target 03_spi_loopback
cmake --build build/m2s010-esram --target 04_spi_flash_cli
cmake --build build/m2s010-esram --target 05_ymodem_flash
```
Every example target automatically produces `.elf`, `.hex`, `.bin`, and `.lst` files and prints the Berkeley memory size summary (`text`, `data`, `bss`) after compiling.

---

### Step 5: Flash or Debug on Hardware
By default, the `debug` and `flash-envm` targets operate on `01_blinky` (controlled by the `DEBUG_APP` cache variable). To switch which example is flashed or debugged, reconfigure with `-DDEBUG_APP=<example_name>`:

```bash
cmake --preset m2s010-esram -DDEBUG_APP=02_uart_hello
```

#### Option A: Interactive Debugging (eSRAM or eNVM)
1. **Terminal 1 — Start the OpenOCD GDB server** (defaults to port `3333`):
   ```bash
   cmake --build build/m2s010-esram --target openocd
   ```
2. **Terminal 2 — Launch GDB** (builds `DEBUG_APP`, loads it, and breaks at `main`):
   ```bash
   cmake --build build/m2s010-esram --target debug
   ```

#### Option B: Standalone Flash to eNVM
Requires an `-envm` preset. This builds the target, erases and writes `<DEBUG_APP>.bin` to `0x60000000`, verifies the image, and resets the board:
```bash
cmake --preset m2s010-envm -DDEBUG_APP=01_blinky
cmake --build build/m2s010-envm --target flash-envm
```

---

## 2. Explanation of Each CMake & Template File

* **`CMakeLists.txt` (Root):** Sets the minimum CMake version (3.21) and project languages (`C`, `CXX`, `ASM`). It creates an interface library (`sf2_cpu_flags`) holding all Cortex-M3 compiler and linker flags (`-mcpu=cortex-m3`, `-mthumb`, `-g3`, `-O0`, `--specs=nano.specs`, `-Wl,--gc-sections`). It then includes `drivers`, `bsp`, `microchip_tools.cmake`, `sf2_helpers.cmake`, `middleware`, and `examples` in strict order so board variables are populated before helpers run.
* **`CMakePresets.json`:** Defines 6 ready-to-use configure presets combining 3 boards (`m2s010_maker`, `m2s090_eval`, `m2s025_creative`) with 2 linker targets (`esram`, `envm`). Each preset automatically sets the build directory and points CMake to `cmake/arm-none-eabi.cmake`.
* **`cmake/arm-none-eabi.cmake`:** The cross-compilation toolchain file. It tells CMake you are targeting a bare-metal ARM system (`Generic`), locates `arm-none-eabi-gcc`, `g++`, `objcopy`, `size`, `gdb`, and `openocd`, and sets `CMAKE_TRY_COMPILE_TARGET_TYPE` to `STATIC_LIBRARY` so compiler checks don't fail trying to link a desktop executable.
* **`cmake/microchip_tools.cmake`:** Locates the Microchip Libero SoC executable (`LIBERO_EXE`) from `LIBERO_DIR` so the `fpga-gen` target can invoke it.
* **`cmake/sf2_helpers.cmake`:** The core automation module. It configures the appropriate GDB script (`esram` vs. `envm`), creates the `openocd`, `flash-envm`, `debug`, and `fpga-gen` custom targets, and defines the `add_sf2_example()` helper function that links examples against `sf2_cpu_flags`, `bsp`, and `sf2_drivers` and generates `.hex`/`.bin`/`.lst` outputs.
* **`bsp/CMakeLists.txt`:** Manages board selection (`BOARD`) and memory layout (`LINKER_TARGET`). It validates that the chosen board directory exists, exposes BSP headers via `bsp_config`, compiles the shared CMSIS assembly startup file (`startup_m2sxxx.S`) into a `bsp` object library, and loads the board-specific subdirectory.
* **`examples/CMakeLists.txt`:** Registers the 5 example application subdirectories (`01_blinky` through `05_ymodem_flash`).
* **`cmake/sf2_esram.gdb.in` & `cmake/sf2_envm.gdb.in`:** GDB startup templates where `@SF2_GDB_PORT@` is replaced at configure time. Both connect to OpenOCD, halt, load the image, and run to `main`. The eSRAM template additionally initializes the stack pointer (`$sp`), program counter (`$pc`), and Vector Table Offset Register (`0xE000ED08`) to `0x20000000` so the CPU boots directly from RAM.

---

## 3. Starter Guide to CMake Commands

### Essential CMake CLI Commands

| Command | Purpose |
| :--- | :--- |
| `cmake --list-presets` | Lists all available presets from `CMakePresets.json`. |
| `cmake --preset <name>` | Configures the project and generates build files in `build/<name>`. |
| `cmake --preset <name> -DVAR=VAL` | Configures while overriding a cache variable (e.g., `-DDEBUG_APP=02_uart_hello`). |
| `cmake --build <dir>` | Compiles all default targets in the specified build directory. |
| `cmake --build <dir> --target <name>` | Builds or runs one specific target (e.g., `01_blinky`, `fpga-gen`, `flash-envm`). |
| `cmake --build <dir> --clean-first` | Deletes previous build artifacts before rebuilding from scratch. |

### CMake Scripting Commands Used in This SDK

* **`cmake_minimum_required(VERSION 3.21)`**: Enforces the minimum CMake version needed to parse the scripts.
* **`project(name C CXX ASM)`**: Names the project and enables C, C++, and Assembly compilers.
* **`set(VAR "val" CACHE TYPE "desc")`**: Creates a persistent variable stored in `CMakeCache.txt` that users can override via `-DVAR=...`.
* **`add_library(name INTERFACE | OBJECT ...)`**:
  * `INTERFACE` libraries (like `sf2_cpu_flags` and `bsp_config`) don't compile code themselves; they bundle flags or include paths for other targets to inherit.
  * `OBJECT` libraries (like `bsp`) compile source files into `.o` object files without archiving them into a `.a` static library.
* **`add_executable(name sources...)`**: Defines an application target (used inside `add_sf2_example` to build `.elf` files).
* **`target_compile_options` / `target_link_options` / `target_compile_definitions` / `target_include_directories`**: Attaches compiler flags, linker flags, `#define` macros, and header search paths directly to a specific target.
* **`target_link_libraries(target PRIVATE|PUBLIC deps...)`**: Links a target against other libraries and automatically inherits their `INTERFACE`/`PUBLIC` flags and headers.
* **`add_subdirectory(dir)`**: Tells CMake to descend into a subfolder and process its `CMakeLists.txt`.
* **`include(file.cmake)`**: Executes another `.cmake` script inline in the current scope.
* **`configure_file(in out @ONLY)`**: Copies a template file (like `sf2_esram.gdb.in`) and replaces `@VARIABLE@` placeholders with their CMake values.
* **`add_custom_target(name COMMAND ...)`**: Creates a runnable action target (like `openocd`, `debug`, `flash-envm`, `fpga-gen`) that executes shell commands instead of compiling code.
* **`add_custom_command(TARGET name POST_BUILD ...)`**: Attaches extra shell commands to run automatically right after a target finishes building (used to generate `.hex`, `.bin`, `.lst`, and print size).
* **`function(name args...)`**: Defines a reusable macro-like block (used to create `add_sf2_example`).