stm32mp1_add_a7_executable(minimal_boot
    OPT_FLAG -O0
    SOURCES
        startup.s
    INCLUDES
        .
)
