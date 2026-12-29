stm32mp1_add_a7_executable(mp1-boot
    IMAGE_NAME fsbl
    IMAGE_TYPE fsbl
    OPT_FLAG -O3
    SOURCES
        startup.s
        main.cc
        systeminit.c
        ${STM32MP1_SHARED_DIR}/system/syscalls.c
        ${STM32MP1_SHARED_DIR}/system/libc_stub.c
        ${STM32MP1_SHARED_DIR}/system/libcpp_stub.cc
        ${STM32MP1_SHARED_DIR}/print.cc
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_ll_usart.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_ll_rcc.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_ll_sdmmc.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_sd.c
        ddr/stm32mp1_ddr.cc
        ddr/stm32mp1_ram.cc
        ddr/ram_tests.cc
        uboot-port/common/memsize.c
        uboot-port/lib/crc32.c
        norflash/qspi_ll.c
        norflash/qspi_norflash_read.c
        gpt/gpt.cc
    INCLUDES
        .
        ${STM32MP1_HAL_DIR}/Inc
        ${STM32MP1_CMSIS_DIR}/Core_A/Include
        ${STM32MP1_CMSIS_DIR}/Device/ST/STM32MP1xx/Include
        ${STM32MP1_SHARED_DIR}
        ddr
        uboot-port/include
        uboot-port/arch/arm/include
)
