set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# ARM GCC Toolchain path
set(TOOLCHAIN_DIR "C:/Microchip/SoftConsole-v2021.1/arm-none-eabi-gcc/bin" CACHE PATH "Path to arm-none-eabi bin directory")

# OpenOCD path
set(OPENOCD_DIR "C:/Microchip/SoftConsole-v2021.1/openocd/bin" CACHE PATH "Path to OpenOCD bin directory")

if(WIN32)
    set(EXE_SUFFIX ".exe")
else()
    set(EXE_SUFFIX "")
endif()

if(TOOLCHAIN_DIR)
    set(TOOLCHAIN_PREFIX "${TOOLCHAIN_DIR}/arm-none-eabi-")
else()
    set(TOOLCHAIN_PREFIX "arm-none-eabi-")
endif()

set(CMAKE_C_COMPILER   "${TOOLCHAIN_PREFIX}gcc${EXE_SUFFIX}")
set(CMAKE_CXX_COMPILER "${TOOLCHAIN_PREFIX}g++${EXE_SUFFIX}")
set(CMAKE_ASM_COMPILER "${TOOLCHAIN_PREFIX}gcc${EXE_SUFFIX}")
set(CMAKE_OBJCOPY      "${TOOLCHAIN_PREFIX}objcopy${EXE_SUFFIX}")
set(CMAKE_SIZE         "${TOOLCHAIN_PREFIX}size${EXE_SUFFIX}")
set(GDB_EXE            "${TOOLCHAIN_PREFIX}gdb${EXE_SUFFIX}" CACHE FILEPATH "Path to GDB executable")

if(OPENOCD_DIR)
    set(OPENOCD_EXE "${OPENOCD_DIR}/openocd${EXE_SUFFIX}" CACHE FILEPATH "Path to OpenOCD executable")
else()
    set(OPENOCD_EXE "openocd${EXE_SUFFIX}" CACHE FILEPATH "Path to OpenOCD executable")
endif()

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
