stm32mp1_add_a7_executable(multicore_a7
    OPT_FLAG -O0
    SOURCES
        startup.s
        main.cc
        ${STM32MP1_SHARED_DIR}/system/irq_init.c
        ${STM32MP1_SHARED_DIR}/system/libc_stub.c
        ${STM32MP1_SHARED_DIR}/system/libcpp_stub.cc
        ${STM32MP1_SHARED_DIR}/system/system_ca7.c
        ${STM32MP1_SHARED_DIR}/system/mmu_ca7.c
        ${STM32MP1_SHARED_DIR}/system/new.cc
    INCLUDES
        .
        ${STM32MP1_HAL_DIR}/Inc
        ${STM32MP1_CMSIS_DIR}/Core_A/Include
        ${STM32MP1_CMSIS_DIR}/Device/ST/STM32MP1xx/Include
        ${STM32MP1_SHARED_DIR}
)
