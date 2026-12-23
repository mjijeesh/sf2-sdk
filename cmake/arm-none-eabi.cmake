# ==============================================================================
# SmartFusion2 SDK - Toolchain & Microchip Host Utilities (microchip_tools.cmake)
# ==============================================================================
# Can be used both as a CMake toolchain file (`-DCMAKE_TOOLCHAIN_FILE=...`) and
# included directly to locate SoftConsole ARM GCC binaries, OpenOCD, and Libero.
# ==============================================================================

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# Prevent CMake compiler sanity checks from trying to link a full hosted executable
# before the board linker script (-T...) is attached.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# ------------------------------------------------------------------------------
# 1. Default Installation Directories (Override via CMake Presets or -D flags)
# ------------------------------------------------------------------------------
set(TOOLCHAIN_DIR "C:/Microchip/SoftConsole-v2021.1/arm-none-eabi-gcc/bin"
    CACHE PATH "Path to arm-none-eabi-gcc bin directory")

set(OPENOCD_DIR "C:/Microchip/SoftConsole-v2021.1/openocd/bin"
    CACHE PATH "Path to SoftConsole OpenOCD bin directory")

set(LIBERO_DIR "C:/Microchip/Libero_SoC_2025.2/Libero_SoC/Designer/bin"
    CACHE PATH "Path to Microchip Libero SoC bin directory")

if(WIN32)
    set(EXE_SUFFIX ".exe")
else()
    set(EXE_SUFFIX "")
endif()

# ------------------------------------------------------------------------------
# 2. ARM Bare-Metal Cross-Compiler & Binutils
# ------------------------------------------------------------------------------
if(TOOLCHAIN_DIR)
    set(TOOLCHAIN_PREFIX "${TOOLCHAIN_DIR}/arm-none-eabi-")
else()
    set(TOOLCHAIN_PREFIX "arm-none-eabi-")
endif()

set(CMAKE_C_COMPILER   "${TOOLCHAIN_PREFIX}gcc${EXE_SUFFIX}")
set(CMAKE_CXX_COMPILER "${TOOLCHAIN_PREFIX}g++${EXE_SUFFIX}")
set(CMAKE_ASM_COMPILER "${TOOLCHAIN_PREFIX}gcc${EXE_SUFFIX}")
set(CMAKE_OBJCOPY      "${TOOLCHAIN_PREFIX}objcopy${EXE_SUFFIX}")
set(CMAKE_OBJDUMP      "${TOOLCHAIN_PREFIX}objdump${EXE_SUFFIX}")
set(CMAKE_SIZE         "${TOOLCHAIN_PREFIX}size${EXE_SUFFIX}")

set(GDB_EXE "${TOOLCHAIN_PREFIX}gdb${EXE_SUFFIX}"
    CACHE FILEPATH "Path to arm-none-eabi-gdb executable")

# ------------------------------------------------------------------------------
# 3. OpenOCD (FlashPro JTAG Server) & Libero SoC (FPGA Bitstream Flow)
# ------------------------------------------------------------------------------
if(OPENOCD_DIR)
    set(OPENOCD_EXE "${OPENOCD_DIR}/openocd${EXE_SUFFIX}"
        CACHE FILEPATH "Path to OpenOCD executable")
else()
    set(OPENOCD_EXE "openocd${EXE_SUFFIX}"
        CACHE FILEPATH "Path to OpenOCD executable")
endif()

if(LIBERO_DIR)
    set(LIBERO_EXE "${LIBERO_DIR}/libero${EXE_SUFFIX}"
        CACHE FILEPATH "Path to Libero SoC executable")
else()
    set(LIBERO_EXE "libero${EXE_SUFFIX}"
        CACHE FILEPATH "Path to Libero SoC executable")
endif()