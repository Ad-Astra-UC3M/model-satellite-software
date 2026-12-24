cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME SiGMA_fc)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    Core/Src/devices/atgm336h.c
    Core/Src/devices/battery.c
    Core/Src/devices/bmp388.c
    Core/Src/devices/bno055.c
    Core/Src/devices/buzzer.c
    Core/Src/devices/led.c
    Core/Src/devices/nmea.c
    Core/Src/devices/servo_power.c
    Core/Src/devices/servo.c
    Core/Src/devices/uart_rx.c
    Core/Src/devices/user_diskio_spi.c
    Core/Src/devices/wio_e5.c
    Core/Src/app/app.c
    Core/Src/app/bench_test.c
    Core/Src/app/commands.c
    Core/Src/app/flight_fsm.c
    Core/Src/app/ias.c
    Core/Src/app/kalman.c
    Core/Src/app/logger.c
    Core/Src/app/persist.c
    Core/Src/app/sensors.c
    Core/Src/app/telemetry.c
    Core/Src/app/time_sync.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    Core/Inc/devices
    Core/Inc/app
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Permitir decimales (%f) en printf/snprintf con newlib-nano (lo usa logger.c)
target_link_options(${CMAKE_PROJECT_NAME} PRIVATE -u _printf_float)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
