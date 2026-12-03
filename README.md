# EnergiCore

**Embedded Linux Energy Monitoring Platform**

EnergiCore is an educational C++17 project that models electrical energy acquisition on Linux. It combines simulated sensors, electrical calculations, concurrent measurement acquisition, Modbus TCP communication and local SQLite persistence in a modular application. It also provides Linux service integration and Yocto build definitions for an ARM64 target.

The native Linux application is the primary demonstration environment. Measurements are simulated; no physical meter or specialized hardware is required.

## Features

- Voltage and current simulation, active power calculation and energy integration.
- Periodic acquisition in a dedicated worker thread with synchronized measurement snapshots.
- Read-only Modbus TCP input registers and a Python client for live measurements.
- Validated runtime configuration, timestamped logging and SQLite measurement history.
- Linux systemd deployment files and service administration scripts.
- Yocto Scarthgap integration: Docker build environment, custom layer, application recipe and image recipe targeting `qemuarm64`.
- CMake/Ninja build system and automated C++ and Python test sources.

## Architecture

```mermaid
flowchart LR
    S[Simulated voltage and current] --> A[Acquisition worker]
    A --> P[Power and energy calculation]
    P --> D[(SQLite history)]
    P --> M[Synchronized measurement store]
    M --> T[Modbus TCP server]
    T <-->|FC04| C[Python client]
    R[Runtime configuration] --> A
    R --> T
    A --> L[Logger]
    T --> L
```

The acquisition worker produces measurements independently of Modbus requests. When persistence is enabled, samples are written to SQLite before the corresponding snapshot is published. The communication thread reads the synchronized snapshot without holding its lock during database operations.

## Technology stack

| Area | Technology |
| --- | --- |
| Application | C++17, standard library, CMake, Ninja |
| Concurrency | C++ threads, mutexes, condition variables |
| Communication | libmodbus, Modbus TCP, Python/PyModbus |
| Persistence | SQLite, prepared statements |
| Linux integration | systemd, dedicated service account |
| Target build definitions | Yocto Project, BitBake, Docker, ARM64 |
| Testing | GoogleTest, CTest, Python integration tests |

## Repository structure

```text
include/energicore/    Public C++ interfaces
src/                  Application and service implementation
config/               Runtime configuration example
simulation/           Python Modbus client and dependencies
tests/                Unit and integration test sources
deploy/systemd/        Linux service and managed configuration
scripts/              Deployment and build utilities
docker/               Yocto build container definition
yocto/meta-energicore/  Custom Yocto layer
docs/                 Architecture and technical documentation
```

## Native Linux quick start

On Ubuntu or Ubuntu under WSL2, install the development dependencies:

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build pkg-config \
  libmodbus-dev libsqlite3-dev sqlite3 python3 python3-venv libgtest-dev
```

From the repository root, build the native applications:

```bash
cmake -S . -B build/native -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF -DENERGICORE_ENABLE_MODBUS=ON
cmake --build build/native --parallel 2
./build/native/energicore
```

### Live monitoring over Modbus TCP

Start the server from the repository root (terminal 1):

```bash
./build/native/energicore_modbus --config config/energicore.conf
```

In terminal 2, prepare and run the Python client:

```bash
python3 -m venv build/modbus-venv
build/modbus-venv/bin/python -m pip install -r simulation/requirements-modbus.txt
build/modbus-venv/bin/python simulation/modbus_client.py \
  --host 127.0.0.1 --port 1502 --samples 5 --interval 1
```

If an EnergiCore systemd service is already listening on port 1502, use the existing service or select a different port in a separate configuration file and use that port in the client. Stop a foreground server with Ctrl+C.

### Register map

The server uses Modbus function code 04, device ID 1, and zero-based input register offsets. Multi-register values are unsigned 32-bit integers, high word first.

| Offset | Registers | Measurement | Scale |
| --- | ---: | --- | --- |
| 0 | 2 | Voltage (V) | 100 |
| 2 | 2 | Current (A) | 1,000 |
| 4 | 2 | Active power (W) | 100 |
| 6 | 2 | Energy (kWh) | 1,000,000 |
| 8 | 1 | Power factor | 1,000 |
| 9 | 2 | Sample counter | 1 |
| 11 | 1 | Status | 1 |

Divide the encoded measurement by its scale to recover the engineering value. The endpoint binds to loopback and supports one active client at a time.

### Configuration and persistence

The example `config/energicore.conf` enables local logging and measurement history:

```ini
port = 1502
sample_period_ms = 1000
log_level = info
log_path = logs/energicore.log
database_path = data/energicore.sqlite3
```

Relative paths are resolved from the working directory. Each process startup creates a new database session; energy totals are session-based. Historical samples remain available across restarts.

```bash
sqlite3 -header -column data/energicore.sqlite3 \
  'SELECT session_id, sample_counter, voltage_v, current_a, active_power_w, energy_kwh FROM measurements ORDER BY session_id DESC, sample_counter DESC LIMIT 10;'
tail -n 20 logs/energicore.log
```

## Automated tests

Prepare the Python environment as shown above, then configure a separate test build:

```bash
cmake -S . -B build/native-tests -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON \
  -DENERGICORE_ENABLE_MODBUS=ON \
  -DPython3_EXECUTABLE="$PWD/build/modbus-venv/bin/python"
cmake --build build/native-tests --parallel 2
ctest --test-dir build/native-tests --output-on-failure --no-tests=error
```

The test suite covers electrical calculations, register encoding, TCP communication, concurrency, runtime configuration, logging and persistence. Results depend on the local build and test environment.

## Embedded Linux integration

The repository provides a native systemd service definition, a dedicated runtime configuration, and installation and verification scripts. The native installation layout uses `/opt/energicore/bin`, `/etc/energicore`, `/var/lib/energicore` and `/var/log/energicore`.

The Yocto layer defines an ARM64 image and packages the application with its runtime dependencies. These target build definitions are provided as integration source assets; the documented runnable demonstration is the native Linux application.

## Engineering scope

EnergiCore is a simulation and learning platform, not a certified energy meter or a hard real-time control system. Its local endpoint is not intended for direct exposure to untrusted networks. The design uses synchronous persistence, session-based energy totals and operator-managed log and database retention.

## Documentation

- [System architecture](docs/ARCHITECTURE.md)
- [Concurrency](docs/CONCURRENCY.md)
- [Configuration, logging and persistence](docs/CONFIGURATION_PERSISTENCE.md)
- [Linux service integration](docs/LINUX_SYSTEM_INTEGRATION.md)
- [Yocto build definitions](docs/YOCTO.md)
