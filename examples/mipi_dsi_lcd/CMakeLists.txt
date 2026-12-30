set(LVGL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lvgl")

file(GLOB_RECURSE LVGL_SOURCES
    "${LVGL_DIR}/src/*.c"
    "${LVGL_DIR}/demos/lv_demos.c"
    "${LVGL_DIR}/demos/widgets/*.c"
    "${LVGL_DIR}/demos/benchmark/*.c"
)

stm32mp1_add_a7_executable(mipi_dsi_lcd
    OPT_FLAG -O0
    HAS_LINK_STDLIB
    SOURCES
        startup.s
        main.cc
        ${STM32MP1_SHARED_DIR}/system/irq_init.c
        ${STM32MP1_SHARED_DIR}/system/libc_stub.c
        ${STM32MP1_SHARED_DIR}/system/libcpp_stub.cc
        ${STM32MP1_SHARED_DIR}/system/system_ca7.c
        mmu_ca7.c
        syscalls.c
        ${STM32MP1_SHARED_DIR}/display/lcd.c
        ${STM32MP1_SHARED_DIR}/display/ft6x06.c
        ${STM32MP1_SHARED_DIR}/display/otm8009a.c
        ${STM32MP1_SHARED_DIR}/stm32hal_patched/stm32mp1xx_hal_ltdc.c
        ${STM32MP1_SHARED_DIR}/stm32hal_patched/stm32mp1xx_hal_ltdc_ex.c
        ${STM32MP1_SHARED_DIR}/stm32hal_patched/stm32mp1xx_hal_dsi.c
        ${STM32MP1_SHARED_DIR}/stm32hal_patched/stm32mp1xx_hal.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_dma.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_dma_ex.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_gpio.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_i2c.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_i2c_ex.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_mdma.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_rcc.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_rcc_ex.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_tim.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_tim_ex.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_uart.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_uart_ex.c
        ${LVGL_SOURCES}
    INCLUDES
        .
        ${LVGL_DIR}
        ${STM32MP1_HAL_DIR}/Inc
        ${STM32MP1_CMSIS_DIR}/Core_A/Include
        ${STM32MP1_CMSIS_DIR}/Device/ST/STM32MP1xx/Include
        ${STM32MP1_SHARED_DIR}
        ${STM32MP1_SHARED_DIR}/display
        ${STM32MP1_SHARED_DIR}/stm32hal_patched
        ${STM32MP1_SHARED_DIR}/drivers
)
