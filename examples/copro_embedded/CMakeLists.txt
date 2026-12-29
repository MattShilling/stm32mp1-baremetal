stm32mp1_add_m4_executable(copro_embedded_m4
    IMAGE_NAME main_m4
    LINKSCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/linkscript_cm4.ld"
    OPT_FLAG -O0
    SOURCES
        startup_cm4.s
        main_cm4.cc
        system_cm4.c
        ${STM32MP1_SHARED_DIR}/system/libc_stub.c
        ${STM32MP1_SHARED_DIR}/system/libcpp_stub.cc
    INCLUDES
        .
        ${STM32MP1_HAL_DIR}/Inc
        ${STM32MP1_CMSIS_DIR}/Core/Include
        ${STM32MP1_CMSIS_DIR}/Device/ST/STM32MP1xx/Include
        ${STM32MP1_SHARED_DIR}
)

find_program(XXD_EXECUTABLE xxd REQUIRED)

set(_m4_elf "${CMAKE_CURRENT_BINARY_DIR}/main_m4.elf")
set(_m4_vectors_bin "${CMAKE_CURRENT_BINARY_DIR}/vectors.bin")
set(_m4_text_bin "${CMAKE_CURRENT_BINARY_DIR}/text.bin")
set(_m4_rodata_bin "${CMAKE_CURRENT_BINARY_DIR}/rodata.bin")
set(_m4_firmware_bin "${CMAKE_CURRENT_BINARY_DIR}/firmware.bin")
set(_m4_firmware_h "${CMAKE_CURRENT_BINARY_DIR}/firmware_m4.h")
set(_m4_vectors_h "${CMAKE_CURRENT_BINARY_DIR}/firmware_m4_vectors.h")

add_custom_command(
    OUTPUT "${_m4_vectors_bin}" "${_m4_vectors_h}" "${_m4_firmware_bin}" "${_m4_firmware_h}"
    COMMAND "${CMAKE_OBJCOPY}" --dump-section .isr_vector="${_m4_vectors_bin}" --dump-section .text="${_m4_text_bin}" --dump-section .rodata="${_m4_rodata_bin}" "${_m4_elf}"
    COMMAND "${XXD_EXECUTABLE}" -i -n build_corem4_vectors_bin vectors.bin "${_m4_vectors_h}"
    COMMAND "${CMAKE_COMMAND}" -E cat "${_m4_text_bin}" "${_m4_rodata_bin}" > "${_m4_firmware_bin}"
    COMMAND "${XXD_EXECUTABLE}" -i -n build_corem4_firmware_bin firmware.bin "${_m4_firmware_h}"
    DEPENDS copro_embedded_m4
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    COMMENT "Generating firmware_m4_vectors.h and firmware_m4.h"
)

add_custom_target(copro_embedded_m4_headers
    DEPENDS "${_m4_firmware_h}" "${_m4_vectors_h}"
)

set_source_files_properties(main_ca7.cc PROPERTIES
    OBJECT_DEPENDS "${_m4_firmware_h};${_m4_vectors_h}"
)

stm32mp1_add_a7_executable(copro_embedded
    LINKSCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/linkscript_ca7.ld"
    OPT_FLAG -O0
    SOURCES
        startup_ca7.s
        main_ca7.cc
        ${STM32MP1_SHARED_DIR}/system/irq_init.c
        ${STM32MP1_SHARED_DIR}/system/libc_stub.c
        ${STM32MP1_SHARED_DIR}/system/libcpp_stub.cc
        ${STM32MP1_SHARED_DIR}/system/system_ca7.c
        ${STM32MP1_SHARED_DIR}/system/mmu_ca7.c
    INCLUDES
        .
        "${CMAKE_CURRENT_BINARY_DIR}"
        ${STM32MP1_HAL_DIR}/Inc
        ${STM32MP1_CMSIS_DIR}/Core_A/Include
        ${STM32MP1_CMSIS_DIR}/Device/ST/STM32MP1xx/Include
        ${STM32MP1_SHARED_DIR}
)
add_dependencies(copro_embedded copro_embedded_m4_headers)
