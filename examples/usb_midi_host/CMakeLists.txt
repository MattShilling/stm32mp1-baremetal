set(_patched_hal "${STM32MP1_SHARED_DIR}/stm32hal_patched")
set(_usb_lib "${STM32MP1_THIRD_PARTY_DIR}/STM32_USB_Host_Library")

stm32mp1_add_a7_executable(usb_midi_host
    OPT_FLAG -O3
    HAS_LINK_STDLIB
    DEFINES
        USE_HAL_DRIVER
    SOURCES
        startup.s
        main.cc
        syscalls.c
        ${STM32MP1_SHARED_DIR}/system/libc_stub.c
        ${STM32MP1_SHARED_DIR}/system/libcpp_stub.cc
        ${STM32MP1_SHARED_DIR}/system/system_ca7.c
        ${STM32MP1_SHARED_DIR}/system/mmu_ca7.c
        ${STM32MP1_SHARED_DIR}/system/irq_init.c
        ${STM32MP1_SHARED_DIR}/drivers/irq_handler.cc
        ${_patched_hal}/stm32mp1xx_hal.c
        ${_patched_hal}/stm32mp1xx_hal_hcd.c
        ${_patched_hal}/stm32mp1xx_ll_usb.c
        ${_patched_hal}/stm32mp1xx_ll_usb_phy.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_gpio.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_rcc.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_rcc_ex.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_ll_rcc.c
        ${_usb_lib}/Core/Src/usbh_core.c
        ${_usb_lib}/Core/Src/usbh_ctlreq.c
        ${_usb_lib}/Core/Src/usbh_ioreq.c
        ${_usb_lib}/Core/Src/usbh_pipes.c
        usbh_conf.cc
        usbh_midi.cc
    INCLUDES
        .
        ${_patched_hal}
        ${STM32MP1_HAL_DIR}/Inc
        ${STM32MP1_CMSIS_DIR}/Core_A/Include
        ${STM32MP1_CMSIS_DIR}/Device/ST/STM32MP1xx/Include
        ${STM32MP1_SHARED_DIR}
        ${_usb_lib}/Core/Inc
)
