cmake_minimum_required(VERSION 3.18)
set(PICO_BOARD pico2 CACHE STRING "Non-wireless RP2350 development board")
if(NOT PICO_BOARD STREQUAL "pico2")
    message(FATAL_ERROR "Select PICO_BOARD=pico2 for this wiring")
endif()
if(NOT PICO_SDK_PATH)
    set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
endif()
include("${PICO_SDK_PATH}/external/pico_sdk_import.cmake")
project(bob39_firmware C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
pico_sdk_init()
add_subdirectory(../core core)
add_subdirectory(../app app)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_SYSTEM_PROCESSOR STREQUAL "cortex-m33")
    # The optimized codec spills intermediate values, and the renderer spills
    # dictionary pointers and word lengths while rasterizing mnemonic pages.
    set_property(SOURCE ../core/codec.cpp TARGET_DIRECTORY bob39_core
        APPEND PROPERTY COMPILE_OPTIONS -fstrub=internal)
    set_property(SOURCE ../p1h/common/render.cpp ../p1h/common/display.cpp
        TARGET_DIRECTORY bob39_app APPEND PROPERTY COMPILE_OPTIONS -fstrub=internal)
endif()
add_executable(bob39 main.cpp ../p1h/firmware/board.cpp)
target_include_directories(bob39 PRIVATE ../p1h/firmware)
target_compile_options(bob39 PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic;-fno-rtti;-fno-exceptions>)
target_link_libraries(bob39 PRIVATE bob39_app pico_stdlib hardware_i2c)
# This polling firmware uses the monotonic hardware timer and no alarm IRQs.
# Stock panic formatting and wall-clock build metadata are unnecessary.
target_compile_definitions(bob39 PRIVATE PICO_TIME_DEFAULT_ALARM_POOL_DISABLED=1
    PICO_NO_BI_PROGRAM_BUILD_DATE=1 PICO_PANIC_FUNCTION=bob39_panic
    PICO_PANIC_FUNCTION_DOES_NOT_RETURN=1)
pico_set_printf_implementation(bob39 none)
pico_enable_stdio_usb(bob39 0)
pico_enable_stdio_uart(bob39 0)
pico_add_extra_outputs(bob39)
