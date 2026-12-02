# EnergiCore - Modbus TCP Communication

## Overview

EnergiCore exposes simulated electrical measurements through
a read-only Modbus TCP interface.

The application uses C++17 and libmodbus on the server side
and PyModbus on the client side.

## Architecture

```mermaid
flowchart LR
    V["Voltage Sensor"] --> P["Power Calculator"]
    I["Current Sensor"] --> P
    P --> E["Energy Calculator"]
    V --> R["Register Mapping"]
    I --> R
    P --> R
    E --> R
    R --> S["C++ Modbus TCP Server"]
    S <-->|"TCP 1502"| C["Python Client"]
    C -.-> D["Future Dashboard"]
```

## Network Configuration

- Transport: TCP/IP
- Default address: 127.0.0.1
- Default port: 1502
- Device ID: 1
- Function code: 04 - Read Input Registers
- Register addressing: zero-based
- Multi-register word order: high word first

## Register Mapping

| Offset | Measurement | Encoding |
| --- | --- | --- |
| 0-1 | Voltage | uint32, V x 100 |
| 2-3 | Current | uint32, A x 1000 |
| 4-5 | Active power | uint32, W x 100 |
| 6-7 | Energy | uint32, kWh x 1000000 |
| 8 | Power factor | uint16, PF x 1000 |
| 9-10 | Sample counter | uint32 |
| 11 | Status | uint16 |

Status value 1 indicates a valid measurement.

## Encoding Example

A voltage of 230 V is encoded as the integer 23000.

The value is split into two 16-bit registers using
high-word-first ordering.

The client reconstructs the original value and divides
it by the specified scaling factor.

## Python Environment

```bash
python3 -m venv build/modbus-venv

build/modbus-venv/bin/python -m pip install \
    -r simulation/requirements-modbus.txt
```

## Native Build

```bash
cmake -S . -B build/modbus-debug -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug \
    -DBUILD_TESTING=ON \
    -DENERGICORE_ENABLE_MODBUS=ON \
    -DPython3_EXECUTABLE="$PWD/build/modbus-venv/bin/python"

cmake --build build/modbus-debug --parallel 6
```

## Run the Server

```bash
./build/modbus-debug/energicore_modbus
```

The server listens on localhost port 1502.

Press Ctrl+C to stop the server.

## Run the Client

From a separate terminal:

```bash
build/modbus-venv/bin/python \
    simulation/modbus_client.py \
    --samples 10
```

The client prints decoded measurements as JSON.

## Automated Testing

```bash
ctest --test-dir build/modbus-debug \
    --output-on-failure --parallel 6
```

The test suite includes register encoding, word ordering,
numeric overflow, TCP communication, invalid register
addresses, read-only mapping, client reconnection, and
graceful server shutdown.

## Production Build

```bash
cmake -S . -B build/modbus-production -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTING=OFF \
    -DENERGICORE_ENABLE_MODBUS=ON

cmake --build build/modbus-production --parallel 6
```

## Security and Current Limitations

The server is restricted to localhost.

Traditional Modbus TCP does not provide authentication
or encryption. External network exposure requires
additional security controls.

This implementation serves one active client at a time.
Acquisition and communication execute in a single thread.

The accumulated energy register supports values up to
4294.967295 kWh with the current scaling factor.

The server stops if a measurement cannot be encoded.
Persistent energy storage and overflow management will
be addressed in future development.

## Future Development

- Concurrent acquisition and communication.
- Thread-safe measurement snapshots.
- Configurable network parameters.
- Persistent energy storage.
- Embedded Linux service integration.
- Yocto packaging and ARM64 deployment.
- Real-time monitoring dashboard.
