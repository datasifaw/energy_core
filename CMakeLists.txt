# ==================================================
# EnergiCore - CMake Build Configuration
# ==================================================

cmake_minimum_required(VERSION 3.16)

project(
    EnergiCore
    VERSION 0.1.0
    DESCRIPTION "Embedded Linux Energy Monitoring Platform"
    LANGUAGES CXX
)

# C++ language configuration
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Generate compilation database
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Thread support
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

# Application target
add_executable(energicore
    src/main.cpp
    src/electrical_measurement.cpp
    src/voltage_sensor.cpp
    src/current_sensor.cpp
    src/power_calculator.cpp
    src/energy_calculator.cpp
)

# Project include directories
target_include_directories(energicore
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

# Application dependencies
target_link_libraries(energicore
    PRIVATE
        Threads::Threads
)

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(energicore
        PRIVATE
            -Wall
            -Wextra
            -Wpedantic
    )
endif()

# Installation rules
include(GNUInstallDirs)

install(
    TARGETS energicore
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Build configuration summary
message(STATUS "EnergiCore version: ${PROJECT_VERSION}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "Compiler version: ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Target system: ${CMAKE_SYSTEM_NAME}")
message(STATUS "Target architecture: ${CMAKE_SYSTEM_PROCESSOR}")