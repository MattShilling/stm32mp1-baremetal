set(_patched_hal "${STM32MP1_SHARED_DIR}/stm32hal_patched")
set(_usb_lib "${STM32MP1_THIRD_PARTY_DIR}/STM32_USB_Device_Library")

stm32mp1_add_a7_executable(usb_msc_device
    OPT_FLAG -O3
    HAS_LINK_STDLIB
    LINK_STDLIB --specs=nosys.specs
    DEFINES
        USE_HAL_DRIVER
    SOURCES
        startup.s
        main.cc
        ${STM32MP1_SHARED_DIR}/system/libc_stub.c
        ${STM32MP1_SHARED_DIR}/system/libcpp_stub.cc
        ${STM32MP1_SHARED_DIR}/system/system_ca7.c
        ${STM32MP1_SHARED_DIR}/system/mmu_ca7.c
        ${STM32MP1_SHARED_DIR}/system/irq_init.c
        ${STM32MP1_SHARED_DIR}/drivers/irq_handler.cc
        ${_patched_hal}/stm32mp1xx_hal.c
        ${_patched_hal}/stm32mp1xx_hal_pcd.c
        ${_patched_hal}/stm32mp1xx_hal_pcd_ex.c
        ${_patched_hal}/stm32mp1xx_ll_usb.c
        ${_patched_hal}/stm32mp1xx_ll_usb_phy.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_gpio.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_rcc.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_hal_rcc_ex.c
        ${STM32MP1_HAL_DIR}/Src/stm32mp1xx_ll_rcc.c
        usbd_conf.c
        usbd_desc.c
        usbd_msc_storage.c
        ${_usb_lib}/Class/MSC/Src/usbd_msc_bot.c
        ${_usb_lib}/Class/MSC/Src/usbd_msc_data.c
        ${_usb_lib}/Class/MSC/Src/usbd_msc_scsi.c
        ${_usb_lib}/Class/MSC/Src/usbd_msc.c
        ${_usb_lib}/Core/Src/usbd_core.c
        ${_usb_lib}/Core/Src/usbd_ctlreq.c
        ${_usb_lib}/Core/Src/usbd_ioreq.c
    INCLUDES
        .
        ${_patched_hal}
        ${STM32MP1_HAL_DIR}/Inc
        ${STM32MP1_CMSIS_DIR}/Core_A/Include
        ${STM32MP1_CMSIS_DIR}/Device/ST/STM32MP1xx/Include
        ${STM32MP1_SHARED_DIR}
        ${_usb_lib}/Class/MSC/Inc
        ${_usb_lib}/Core/Inc
)
