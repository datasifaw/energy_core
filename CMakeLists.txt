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

# Core business logic library
add_library(energicore_core STATIC
    src/electrical_measurement.cpp
    src/voltage_sensor.cpp
    src/current_sensor.cpp
    src/power_calculator.cpp
    src/energy_calculator.cpp
)

target_include_directories(energicore_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

# Application target
add_executable(energicore
    src/main.cpp
)

target_link_libraries(energicore
    PRIVATE
        energicore_core
        Threads::Threads
)

# Compiler warnings
function(energicore_enable_warnings target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target}
            PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    endif()
endfunction()

energicore_enable_warnings(energicore_core)
energicore_enable_warnings(energicore)

# Testing configuration
include(CTest)

if(BUILD_TESTING)
    find_package(GTest REQUIRED)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)

    add_executable(energicore_tests
        tests/test_energicore.cpp
    )

    # Support both older and newer CMake FindGTest targets.
    if(TARGET GTest::gtest_main)
        set(ENERGICORE_GTEST_TARGET GTest::gtest_main)
    else()
        set(ENERGICORE_GTEST_TARGET GTest::Main)
    endif()

    target_link_libraries(energicore_tests
        PRIVATE
            energicore_core
            ${ENERGICORE_GTEST_TARGET}
            Threads::Threads
    )

    energicore_enable_warnings(energicore_tests)

    include(GoogleTest)

    gtest_discover_tests(energicore_tests
        DISCOVERY_TIMEOUT 30
        PROPERTIES
            LABELS unit
            TIMEOUT 30
    )

    add_test(
        NAME EnergiCore.ApplicationIntegration
        COMMAND
            ${Python3_EXECUTABLE}
            ${PROJECT_SOURCE_DIR}/tests/test_integration.py
            $<TARGET_FILE:energicore>
    )

    set_tests_properties(
        EnergiCore.ApplicationIntegration
        PROPERTIES
            LABELS integration
            TIMEOUT 90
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
message(STATUS "Build testing: ${BUILD_TESTING}")
