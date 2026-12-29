stm32mp1_add_m4_executable(copro_rproc_m4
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

stm32mp1_add_a7_executable(copro_rproc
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
        ${STM32MP1_HAL_DIR}/Inc
        ${STM32MP1_CMSIS_DIR}/Core_A/Include
        ${STM32MP1_CMSIS_DIR}/Device/ST/STM32MP1xx/Include
        ${STM32MP1_SHARED_DIR}
)
