find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(STM32MP1_ROOT_DIR "${CMAKE_SOURCE_DIR}")
set(STM32MP1_SHARED_DIR "${STM32MP1_ROOT_DIR}/shared")
set(STM32MP1_THIRD_PARTY_DIR "${STM32MP1_ROOT_DIR}/third-party")
set(STM32MP1_HAL_DIR "${STM32MP1_THIRD_PARTY_DIR}/STM32MP1xx_HAL_Driver")
set(STM32MP1_CMSIS_DIR "${STM32MP1_THIRD_PARTY_DIR}/CMSIS")
set(STM32MP1_SCRIPTS_DIR "${STM32MP1_ROOT_DIR}/scripts")

set(STM32MP1_CA7_MCU_FLAGS
    -mcpu=cortex-a7
    -march=armv7ve
    -mfpu=neon-vfpv4
    -mlittle-endian
    -mfloat-abi=hard
)

set(STM32MP1_CM4_MCU_FLAGS
    -mcpu=cortex-m4
    -mfpu=fpv4-sp-d16
    -mthumb
    -mlittle-endian
    -mfloat-abi=hard
)

function(_stm32mp1_configure_common target)
    set(options NO_UIMG)
    set(oneValueArgs LINKSCRIPT OPT_FLAG IMAGE_TYPE IMAGE_NAME)
    set(multiValueArgs SOURCES INCLUDES DEFINES EXTRA_C_FLAGS EXTRA_CXX_FLAGS EXTRA_LD_FLAGS LINK_STDLIB MCU_FLAGS)
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(NOT ARG_OPT_FLAG)
        set(ARG_OPT_FLAG -O0)
    endif()
    if(NOT ARG_LINKSCRIPT)
        set(ARG_LINKSCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/linkscript.ld")
    endif()
    if(NOT ARG_IMAGE_NAME)
        set(ARG_IMAGE_NAME "main")
    endif()

    foreach(src IN LISTS ARG_SOURCES)
        get_filename_component(ext "${src}" LAST_EXT)
        if(ext STREQUAL ".s" OR ext STREQUAL ".S")
            set_source_files_properties("${src}" PROPERTIES LANGUAGE ASM)
        elseif(ext STREQUAL ".cc" OR ext STREQUAL ".cpp" OR ext STREQUAL ".cxx")
            set_source_files_properties("${src}" PROPERTIES LANGUAGE CXX)
        elseif(ext STREQUAL ".c")
            set_source_files_properties("${src}" PROPERTIES LANGUAGE C)
        endif()
    endforeach()

    add_executable(${target} ${ARG_SOURCES})
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME "${ARG_IMAGE_NAME}"
        SUFFIX ".elf"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        LINK_DEPENDS "${ARG_LINKSCRIPT}"
    )

    target_include_directories(${target} PRIVATE ${ARG_INCLUDES})

    target_compile_definitions(${target} PRIVATE
        USE_FULL_LL_DRIVER
        STM32MP157Cxx
        STM32MP1
        ${ARG_DEFINES}
    )

    set(_common_c_cxx_flags
        ${ARG_MCU_FLAGS}
        ${ARG_OPT_FLAG}
        -g2
        -fno-common
        -fdata-sections
        -ffunction-sections
        -nostartfiles
        ${ARG_EXTRA_C_FLAGS}
    )

    target_compile_options(${target} PRIVATE
        $<$<COMPILE_LANGUAGE:ASM>:${ARG_MCU_FLAGS}>
        $<$<COMPILE_LANGUAGE:C>:${_common_c_cxx_flags}>
        $<$<COMPILE_LANGUAGE:CXX>:${_common_c_cxx_flags}
            -std=c++2a
            -fno-rtti
            -fno-exceptions
            -fno-unwind-tables
            -fno-threadsafe-statics
            -mno-unaligned-access
            -Werror=return-type
            -Wdouble-promotion
            -Wno-register
            -Wno-volatile
            ${ARG_EXTRA_CXX_FLAGS}>
    )

    target_link_options(${target} PRIVATE
        ${ARG_MCU_FLAGS}
        -Wl,--gc-sections
        -Wl,-Map,${CMAKE_CURRENT_BINARY_DIR}/${ARG_IMAGE_NAME}.map,--cref
        -T${ARG_LINKSCRIPT}
        ${ARG_LINK_STDLIB}
        -nostartfiles
        -ffreestanding
        ${ARG_EXTRA_LD_FLAGS}
    )

    set(_elf "${CMAKE_CURRENT_BINARY_DIR}/${ARG_IMAGE_NAME}.elf")
    set(_bin "${CMAKE_CURRENT_BINARY_DIR}/${ARG_IMAGE_NAME}.bin")

    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_OBJCOPY}" -O binary "${_elf}" "${_bin}"
        COMMAND "${CMAKE_SIZE}" -d "${_elf}"
        COMMENT "Generating ${_bin}"
    )

    if(ARG_IMAGE_TYPE STREQUAL "fsbl")
        set(_stm32 "${CMAKE_CURRENT_BINARY_DIR}/${ARG_IMAGE_NAME}.stm32")
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/fsbl_header.py" "${_bin}" "${_stm32}"
            COMMENT "Generating ${_stm32}"
        )
    elseif(NOT ARG_NO_UIMG)
        set(_uimg "${CMAKE_CURRENT_BINARY_DIR}/a7-main.uimg")
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${Python3_EXECUTABLE}" "${STM32MP1_SCRIPTS_DIR}/uimg_header.py" "${_bin}" "${_uimg}"
            COMMENT "Generating ${_uimg}"
        )
    endif()
endfunction()

function(stm32mp1_add_a7_executable target)
    set(options NO_UIMG HAS_LINK_STDLIB)
    set(oneValueArgs LINKSCRIPT OPT_FLAG IMAGE_TYPE IMAGE_NAME)
    set(multiValueArgs SOURCES INCLUDES DEFINES EXTRA_C_FLAGS EXTRA_CXX_FLAGS EXTRA_LD_FLAGS LINK_STDLIB)
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    set(_stdlib -nostdlib)
    if(ARG_HAS_LINK_STDLIB)
        set(_stdlib ${ARG_LINK_STDLIB})
    endif()

    set(_extra_opts "")
    if(ARG_NO_UIMG)
        list(APPEND _extra_opts NO_UIMG)
    endif()

    _stm32mp1_configure_common(${target}
        ${_extra_opts}
        LINKSCRIPT "${ARG_LINKSCRIPT}"
        OPT_FLAG "${ARG_OPT_FLAG}"
        IMAGE_TYPE "${ARG_IMAGE_TYPE}"
        IMAGE_NAME "${ARG_IMAGE_NAME}"
        MCU_FLAGS ${STM32MP1_CA7_MCU_FLAGS}
        DEFINES CORE_CA7 ${ARG_DEFINES}
        SOURCES ${ARG_SOURCES}
        INCLUDES ${ARG_INCLUDES}
        EXTRA_C_FLAGS ${ARG_EXTRA_C_FLAGS}
        EXTRA_CXX_FLAGS ${ARG_EXTRA_CXX_FLAGS}
        EXTRA_LD_FLAGS ${ARG_EXTRA_LD_FLAGS}
        LINK_STDLIB ${_stdlib}
    )
endfunction()

function(stm32mp1_add_m4_executable target)
    set(options)
    set(oneValueArgs LINKSCRIPT OPT_FLAG IMAGE_NAME)
    set(multiValueArgs SOURCES INCLUDES DEFINES EXTRA_C_FLAGS EXTRA_CXX_FLAGS EXTRA_LD_FLAGS)
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    _stm32mp1_configure_common(${target}
        NO_UIMG
        LINKSCRIPT "${ARG_LINKSCRIPT}"
        OPT_FLAG "${ARG_OPT_FLAG}"
        IMAGE_NAME "${ARG_IMAGE_NAME}"
        MCU_FLAGS ${STM32MP1_CM4_MCU_FLAGS}
        DEFINES CORE_CM4 ARM_MATH_CM4 ${ARG_DEFINES}
        SOURCES ${ARG_SOURCES}
        INCLUDES ${ARG_INCLUDES}
        EXTRA_C_FLAGS ${ARG_EXTRA_C_FLAGS}
        EXTRA_CXX_FLAGS ${ARG_EXTRA_CXX_FLAGS}
        EXTRA_LD_FLAGS ${ARG_EXTRA_LD_FLAGS}
        LINK_STDLIB -nostdlib
    )
endfunction()
