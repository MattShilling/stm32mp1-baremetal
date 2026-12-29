set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_arm_hints "")
file(GLOB _local_arm_dirs "$ENV{HOME}/opt/arm-gnu-toolchain-*/bin")
if(_local_arm_dirs)
    list(APPEND _arm_hints ${_local_arm_dirs})
endif()

find_program(CMAKE_C_COMPILER arm-none-eabi-gcc HINTS ${_arm_hints} REQUIRED)
find_program(CMAKE_CXX_COMPILER arm-none-eabi-g++ HINTS ${_arm_hints} REQUIRED)
find_program(CMAKE_ASM_COMPILER arm-none-eabi-gcc HINTS ${_arm_hints} REQUIRED)
find_program(CMAKE_OBJCOPY arm-none-eabi-objcopy HINTS ${_arm_hints} REQUIRED)
find_program(CMAKE_OBJDUMP arm-none-eabi-objdump HINTS ${_arm_hints} REQUIRED)
find_program(CMAKE_SIZE arm-none-eabi-size HINTS ${_arm_hints} REQUIRED)
find_program(CMAKE_AR arm-none-eabi-ar HINTS ${_arm_hints} REQUIRED)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
