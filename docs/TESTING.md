# EnergiCore - Testing and Validation

## 1. Overview

EnergiCore uses automated unit tests, component integration
tests, application integration tests, and dynamic memory
analysis to validate its embedded Linux application.

## 2. Testing Tools

| Tool | Purpose |
| --- | --- |
| GoogleTest | C++ unit testing |
| CTest | Automated test execution |
| Python | Application integration testing |
| Valgrind | Memory error and leak detection |
| Clang-format | Source code formatting validation |

## 3. Testing Architecture

```mermaid
flowchart TD
    CORE["EnergiCore Core Library"]
    CORE --> APP["Application"]
    CORE --> UNIT["GoogleTest Suite"]
    UNIT --> CTEST["CTest"]
    APP --> INTEGRATION["Python Integration Test"]
    INTEGRATION --> CTEST
    APP --> VALGRIND["Valgrind"]
    UNIT --> VALGRIND
    CTEST --> REPORT["Validation Report"]
    VALGRIND --> REPORT
```

## 4. Unit Test Coverage

The permanent test suite validates:

- Electrical measurement validation.
- Voltage sensor configuration and output ranges.
- Current sensor configuration and output ranges.
- Reproducible sensor measurements.
- Active power calculations.
- Energy accumulation.
- Zero-value electrical scenarios.
- Invalid and non-finite inputs.
- Numerical overflow handling.
- Preservation of internal state after errors.
- Independent energy calculator instances.
- Complete electrical component integration.

## 5. Debug Build and Testing

```bash
cmake -S . -B build/native-debug -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug \
    -DBUILD_TESTING=ON

cmake --build build/native-debug --parallel 6

ctest --test-dir build/native-debug --output-on-failure
```

## 6. Release Build and Testing

```bash
cmake -S . -B build/native-release -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTING=ON

cmake --build build/native-release --parallel 6

ctest --test-dir build/native-release --output-on-failure
```

## 7. Run Individual Test Categories

Run unit and component tests:

```bash
ctest --test-dir build/native-debug \
    -L unit --output-on-failure
```

Run the application integration test:

```bash
ctest --test-dir build/native-debug \
    -L integration --output-on-failure
```

Run GoogleTest directly:

```bash
./build/native-debug/energicore_tests
```

## 8. Application Integration Testing

The integration test executes the complete application and
validates measurement counts, electrical ranges, power
calculation consistency, energy accumulation, elapsed time,
and normal process termination.

Floating-point tolerances account for console output rounding.

## 9. Memory Validation

Run Valgrind against the application:

```bash
valgrind --leak-check=full \
    --show-leak-kinds=all \
    --errors-for-leak-kinds=definite,indirect,possible \
    --track-origins=yes \
    --error-exitcode=99 \
    ./build/native-debug/energicore
```

Run Valgrind against the test executable:

```bash
valgrind --leak-check=full \
    --show-leak-kinds=all \
    --errors-for-leak-kinds=definite,indirect,possible \
    --track-origins=yes \
    --error-exitcode=99 \
    ./build/native-debug/energicore_tests
```

## 10. Formatting Validation

```bash
clang-format --dry-run --Werror \
    src/*.cpp \
    include/energicore/*.hpp \
    tests/test_energicore.cpp
```

## 11. Production Build

Testing dependencies can be disabled for deployment builds:

```bash
cmake -S . -B build/production -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTING=OFF

cmake --build build/production --parallel 6
```

GoogleTest and Python are not required when BUILD_TESTING
is disabled.

This supports future Yocto cross-compilation and packaging.

## 12. Validation Criteria

- All registered CTest tests pass in Debug and Release.
- The application integration test passes.
- Valgrind reports no memory errors.
- No definite, indirect, or possible memory leaks are detected.
- Source code formatting validation passes.
- The production build succeeds without testing dependencies.
- Generated build artifacts remain excluded from Git.

These criteria describe the expected validation results.
Actual results must be verified by executing the test suite.

## 13. Future Improvements

Future development will introduce continuous integration,
coverage measurement, protocol integration testing,
concurrency testing, and ARM64 target validation.
