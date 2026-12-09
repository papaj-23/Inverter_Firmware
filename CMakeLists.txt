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
set(CMAKE_PROJECT_NAME falownik_1)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)
add_subdirectory(FreeRTOS)

# CubeMX regenerates these definitions. Keep the application and port vectors active.
set_property(SOURCE Core/Src/stm32g4xx_it.c APPEND PROPERTY COMPILE_DEFINITIONS
    SVC_Handler=CubeMX_SVC_Handler
    PendSV_Handler=CubeMX_PendSV_Handler
    SysTick_Handler=CubeMX_SysTick_Handler
    EXTI15_10_IRQHandler=CubeMX_EXTI15_10_IRQHandler
)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    Core/Src/app.c
    Core/Src/callbacks.c
    Core/Src/debug_uart.c
    Core/Src/fram.c
    Core/Src/inverter.c
    Core/Src/oled.c
    Core/Src/scalar_pwm.c
    Core/Src/ui.c
    Lib/ssd1309/interface/driver_ssd1309_interface.c
    Lib/ssd1309/src/driver_ssd1309.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    Lib/ssd1309/interface
    Lib/ssd1309/src
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx
    freertos
)

add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND "${CMAKE_SIZE}" -B "$<TARGET_FILE:${CMAKE_PROJECT_NAME}>"
    VERBATIM
)
