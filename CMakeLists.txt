cmake_minimum_required(VERSION 3.16)

project(
    EnergiCore
    VERSION 0.1.0
    DESCRIPTION "Embedded Linux Energy Monitoring Platform"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(
    ENERGICORE_ENABLE_MODBUS
    "Build the Modbus TCP server"
    ON
)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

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

# Core electrical business logic.
add_library(energicore_core STATIC
    src/electrical_measurement.cpp
    src/voltage_sensor.cpp
    src/current_sensor.cpp
    src/power_calculator.cpp
    src/energy_calculator.cpp
    src/modbus_register_map.cpp
)

target_include_directories(energicore_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

energicore_enable_warnings(energicore_core)

# Standalone electrical simulation application.
add_executable(energicore
    src/main.cpp
)

target_link_libraries(energicore
    PRIVATE
        energicore_core
        Threads::Threads
)

energicore_enable_warnings(energicore)

# Modbus TCP server application.
if(ENERGICORE_ENABLE_MODBUS)
    find_package(PkgConfig REQUIRED)

    pkg_check_modules(
        LIBMODBUS
        REQUIRED
        IMPORTED_TARGET
        libmodbus
    )

    add_executable(energicore_modbus
        src/modbus_server.cpp
    )

    target_link_libraries(energicore_modbus
        PRIVATE
            energicore_core
            PkgConfig::LIBMODBUS
            Threads::Threads
    )

    energicore_enable_warnings(energicore_modbus)
endif()

# Automated testing.
include(CTest)

if(BUILD_TESTING)
    find_package(GTest REQUIRED)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)

    add_executable(energicore_tests
        tests/test_energicore.cpp
        tests/test_modbus_register_map.cpp
    )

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

    if(ENERGICORE_ENABLE_MODBUS)
        add_test(
            NAME EnergiCore.ModbusTcpIntegration
            COMMAND
                ${Python3_EXECUTABLE}
                ${PROJECT_SOURCE_DIR}/tests/test_modbus_tcp.py
                $<TARGET_FILE:energicore_modbus>
        )

        set_tests_properties(
            EnergiCore.ModbusTcpIntegration
            PROPERTIES
                LABELS "integration;modbus"
                TIMEOUT 60
        )
    endif()
endif()

# Installation.
include(GNUInstallDirs)

install(
    TARGETS energicore
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(ENERGICORE_ENABLE_MODBUS)
    install(
        TARGETS energicore_modbus
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

message(STATUS "EnergiCore version: ${PROJECT_VERSION}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Target system: ${CMAKE_SYSTEM_NAME}")
message(STATUS "Target architecture: ${CMAKE_SYSTEM_PROCESSOR}")
message(STATUS "Build testing: ${BUILD_TESTING}")
message(STATUS "Modbus TCP: ${ENERGICORE_ENABLE_MODBUS}")

# BEGIN SPRINT 3 CONCURRENCY
target_sources(energicore_core PRIVATE src/acquisition_service.cpp)
target_link_libraries(energicore_core PUBLIC Threads::Threads)
if(BUILD_TESTING)
    target_sources(energicore_tests PRIVATE tests/test_concurrency.cpp)
    if(ENERGICORE_ENABLE_MODBUS)
        add_test(NAME EnergiCore.ConcurrencyTcpIntegration
            COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tests/test_concurrency_tcp.py $<TARGET_FILE:energicore_modbus>)
        set_tests_properties(EnergiCore.ConcurrencyTcpIntegration PROPERTIES LABELS "integration;concurrency" TIMEOUT 60)
    endif()
endif()
# END SPRINT 3 CONCURRENCY

# BEGIN SPRINT 4 PERSISTENCE
find_package(SQLite3 REQUIRED)
target_sources(energicore_core PRIVATE
    src/runtime_config.cpp
    src/logger.cpp
    src/measurement_database.cpp
)
target_link_libraries(energicore_core PUBLIC SQLite::SQLite3 Threads::Threads)

if(BUILD_TESTING)
    target_sources(energicore_tests PRIVATE tests/test_persistence.cpp)
    if(ENERGICORE_ENABLE_MODBUS)
        add_test(NAME EnergiCore.PersistenceTcpIntegration
            COMMAND ${Python3_EXECUTABLE}
                ${PROJECT_SOURCE_DIR}/tests/test_persistence_tcp.py
                $<TARGET_FILE:energicore_modbus>)
        set_tests_properties(EnergiCore.PersistenceTcpIntegration PROPERTIES
            LABELS "integration;persistence" TIMEOUT 90)
    endif()
endif()

include(GNUInstallDirs)
install(FILES config/energicore.conf DESTINATION ${CMAKE_INSTALL_DATADIR}/energicore)
# END SPRINT 4 PERSISTENCE
