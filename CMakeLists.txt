cmake_minimum_required(VERSION 3.20)

project(stm32mp1_baremetal LANGUAGES C CXX ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include("${CMAKE_SOURCE_DIR}/cmake/stm32mp1_baremetal.cmake")

add_subdirectory(bootloaders/mp1-boot)
add_subdirectory(examples)
