# EnergiCore

**Embedded Linux Energy Monitoring Platform**

![Status](https://img.shields.io/badge/Status-In_Development-orange)
![Language](https://img.shields.io/badge/Language-C%2B%2B17-blue)
![Platform](https://img.shields.io/badge/Platform-Embedded_Linux-green)
![Architecture](https://img.shields.io/badge/Target-ARM64-red)
![Yocto](https://img.shields.io/badge/Yocto-Scarthgap-purple)
![Protocol](https://img.shields.io/badge/Protocol-Modbus_TCP-blue)
![Simulation](https://img.shields.io/badge/Simulation-QEMU-orange)

---

## 1. Project Overview

EnergiCore is an open-source-oriented embedded Linux project
focused on industrial energy monitoring, communication,
system integration, and software validation.

The project aims to develop a complete embedded Linux platform
capable of simulating electrical measurements, processing
energy data, and exposing measurements through the Modbus
TCP industrial communication protocol.

The target system will run on a virtual ARM64 platform
using QEMU, without requiring physical hardware.

The embedded Linux distribution will be built using the
Yocto Project and BitBake.

> Project status: Initial setup and architecture design.
> Application development and embedded system integration
> are planned for upcoming development phases.

---

## 2. Project Objectives

- Develop a modular embedded application using modern C++.
- Simulate electrical measurements and energy consumption.
- Implement industrial communication using Modbus TCP.
- Build a customized embedded Linux distribution with Yocto.
- Perform ARM64 cross-compilation.
- Integrate the application into a custom Yocto layer.
- Manage application lifecycle using systemd.
- Simulate an embedded ARM64 target using QEMU.
- Implement multithreading and thread synchronization.
- Perform unit, integration, and system testing.
- Diagnose software and memory issues using GDB and Valgrind.
- Provide a reproducible Docker-based build environment.
- Implement automated build and validation pipelines.
- Maintain professional technical documentation.

---

## 3. Planned Features

### Electrical Measurements

- Voltage measurement (V).
- Current measurement (A).
- Active power calculation (W).
- Energy consumption calculation (kWh).
- Power factor simulation.
- Configurable measurement frequency.
- Measurement validation and error handling.

### Industrial Communication

- Modbus TCP server implemented in C++.
- Modbus register mapping.
- Python-based Modbus TCP client.
- Network connection management.
- Communication error handling.
- Configurable network parameters.

### Embedded Linux Platform

- Customized Yocto Linux distribution.
- ARM64 target architecture.
- Linux kernel configuration.
- Virtual hardware integration.
- Custom root filesystem.
- systemd service integration.
- Application logging and diagnostics.

### Monitoring and Simulation

- Virtual electrical sensors.
- Real-time measurement visualization.
- Historical measurement tracking.
- Configurable simulation scenarios.
- Fault injection and error simulation.

### Software Quality

- Unit testing.
- Integration testing.
- Memory analysis.
- Remote debugging.
- Automated code formatting.
- Continuous integration.

---

## 4. General System Architecture

<!-- energicore-architecture:start -->

### General System Architecture — Design Baseline

```mermaid
flowchart TB
 subgraph HOST["Development and monitoring host"]
  CLIENT["Python monitoring client"]
  BUILD["Yocto / BitBake"]
 end
 subgraph TARGET["QEMU ARM64 target"]
  SENSOR["Simulated voltage and current"] --> APP["C++ measurement and energy manager"]
  APP --> MAP["Modbus register map"] --> SERVER["libmodbus TCP server"]
  SERVER --- OS["Linux / systemd / root filesystem"]
  OS --- HW["Virtual ARM64 hardware"]
 end
 BUILD -->|Kernel and root filesystem| TARGET
 CLIENT <-->|Modbus TCP| SERVER
```

[Detailed General System Architecture](docs/ARCHITECTURE.md#01-general-system-architecture)

<!-- energicore-architecture:end -->


The planned system is organized into the following layers:

- Host monitoring and supervision.
- Industrial communication.
- Embedded application.
- Embedded Linux operating system.
- Virtual hardware platform.
- Simulated electrical sensors.

The host monitoring application will communicate with the
embedded target using Modbus TCP.

The embedded application will acquire simulated measurements,
process electrical data, and expose the results through
Modbus registers.

See [Architecture documentation](docs/ARCHITECTURE.md) for all 14 design diagrams.

---

## 5. Development Environment Architecture

<!-- energicore-architecture:start -->

### Development Environment Architecture — Design Baseline

```mermaid
flowchart TB
 subgraph WIN["Windows 11 x86-64"]
  UI["VS Code UI"]
  subgraph WSL["WSL2 Ubuntu 26.04"]
   REPO["Local Git repository"]
   TOOLS["GCC / CMake / Ninja / GDB"]
   CLI["Docker CLI"]
   QEMU["QEMU ARM64 / TCG"]
   REPO --> TOOLS
  end
  subgraph DD["Docker Desktop WSL2 backend"]
   ENGINE["Docker Engine"] --> CONT["Ubuntu 24.04 build container"]
   CONT --> BB["Yocto / BitBake"]
  end
 end
 UI -->|WSL extension| REPO
 CLI -->|Unix socket| ENGINE
 REPO -->|Mounted source workspace| CONT
 BB -->|Export build artifacts| QEMU
```

[Detailed Development Environment Architecture](docs/ARCHITECTURE.md#02-development-environment-architecture)

<!-- energicore-architecture:end -->


The development environment is based on Windows 11,
WSL2, Ubuntu, Visual Studio Code, and Docker.

### Development Host

- Host operating system: Windows 11.
- Linux environment: Ubuntu 26.04 LTS through WSL2.
- Host architecture: x86-64.
- Source code editor: Visual Studio Code.
- Version control: Git.

### Embedded Linux Build Environment

- Container platform: Docker.
- Container operating system: Ubuntu 24.04 LTS.
- Embedded Linux build framework: Yocto Project.
- Build engine: BitBake.
- Planned Yocto release: Scarthgap 5.0 LTS.

### Virtual Target

- Target architecture: ARM64 / AArch64.
- Emulator: QEMU System.
- Virtual machine type: virt.
- CPU emulation: TCG.

The Docker build environment is intended to isolate Yocto
dependencies from the native development environment.

---

## 6. Software Architecture

<!-- energicore-architecture:start -->

### Software Component Architecture — Design Baseline

```mermaid
flowchart TB
 MAIN["Application lifecycle"] --> CFG["Configuration"]
 MAIN --> ACQ["Measurement worker"]
 MAIN --> NET["Modbus server worker"]
 SIM["Simulated measurement provider"] --> ACQ
 ACQ --> VALID["Measurement validation"] --> CALC["Power and energy calculation"] --> STORE["Thread-safe snapshot store"]
 STORE --> ENC["Register encoder"] --> NET
 NET --> LIB["libmodbus"] --> TCP["TCP socket"]
 ACQ --> LOG["Diagnostics and logging"]
 NET --> LOG
```

[Detailed Software Component Architecture](docs/ARCHITECTURE.md#03-software-component-architecture)

<!-- energicore-architecture:end -->


The embedded application will follow a modular architecture.

### Measurement Module

Responsible for acquiring, validating, and representing
electrical measurements.

### Energy Calculation Module

Responsible for calculating active power and accumulating
energy consumption over time.

### Communication Module

Responsible for managing the Modbus TCP server and exposing
electrical measurements through Modbus registers.

### Configuration Module

Responsible for loading and validating application
configuration parameters.

### Diagnostics Module

Responsible for application logging, error reporting,
and runtime diagnostics.

### Simulation Module

Responsible for generating virtual electrical measurements
and configurable test scenarios.

### Application Lifecycle Module

Responsible for application initialization, execution,
thread management, and graceful shutdown.

---

## 7. Virtual Hardware Architecture

<!-- energicore-architecture:start -->

[Detailed Virtual Hardware Architecture](docs/ARCHITECTURE.md#04-virtual-hardware-architecture)

<!-- energicore-architecture:end -->


The embedded target will be emulated using QEMU.

The planned virtual platform includes:

- ARM64 virtual CPU.
- Virtual RAM.
- Virtual storage.
- Virtual Ethernet interface.
- Virtual serial console.
- Device Tree describing supported virtual hardware.

Physical electrical sensors are not required.

Electrical measurements will be generated by software
simulation.

QEMU-based validation does not replace physical hardware
validation, electrical calibration, or real-time
performance measurements.

---

## 8. Industrial Communication Architecture

<!-- energicore-architecture:start -->

### Modbus TCP Communication Architecture — Design Baseline

```mermaid
flowchart LR
 CLIENT["Python / PyModbus client"] -->|127.0.0.1:1502| FWD["QEMU user-network port forwarding"]
 FWD -->|Guest TCP port 1502| NIC["Guest virtual Ethernet"]
 NIC --> STACK["Linux TCP/IP stack"] --> SERVER["C++ libmodbus server"]
 SERVER --> REG["Read-only input registers"]
 CAP["Host packet capture when supported"] -.-> FWD
```

[Detailed Modbus TCP Communication Architecture](docs/ARCHITECTURE.md#05-modbus-tcp-communication-architecture)

[Detailed Modbus Request Response Sequence](docs/ARCHITECTURE.md#06-modbus-request-response-sequence)

<!-- energicore-architecture:end -->


EnergiCore will implement the Modbus TCP protocol.

### Embedded Target

- C++ application.
- libmodbus library.
- Modbus TCP server.
- Measurement register mapping.

### Monitoring Host

- Python application.
- PyModbus client.
- Monitoring dashboard.
- Integration test tools.

The initial development environment will use a configurable
non-privileged TCP port for local testing.

The standard Modbus TCP port is 502.

Traditional Modbus TCP does not provide built-in encryption
or authentication. Development endpoints will therefore
be restricted to controlled test environments.

---

## 9. Yocto Build Architecture

<!-- energicore-architecture:start -->

### Yocto Build Architecture — Design Baseline

```mermaid
flowchart TB
 SRC["EnergiCore Git source"] --> META["meta-energicore"]
 POKY["Poky / OE-Core / BSP metadata"] --> BB["BitBake task scheduler"]
 META --> BB
 CONF["local.conf / bblayers.conf / MACHINE=qemuarm64"] --> BB
 BB --> FETCH["Fetch and unpack"] --> PATCH["Patch"] --> CONFIG["Configure"] --> COMPILE["Cross-compile for ARM64"] --> INSTALL["Install and package"] --> ROOT["Construct root filesystem"] --> IMAGE["Kernel and image artifacts"]
 CACHE["Downloads and shared-state cache"] <--> BB
 BB --> SDK["Optional cross-development SDK"]
 IMAGE --> QEMU["QEMU runtime"]
```

[Detailed Yocto Build Architecture](docs/ARCHITECTURE.md#07-yocto-build-architecture)

[Detailed Yocto Layer Structure](docs/ARCHITECTURE.md#08-yocto-layer-structure)

<!-- energicore-architecture:end -->


The embedded Linux distribution will be generated using
the Yocto Project.

The planned Yocto integration includes:

- Poky reference distribution.
- BitBake build engine.
- OpenEmbedded metadata.
- QEMU ARM64 machine configuration.
- Linux kernel and Device Tree.
- Root filesystem generation.
- Cross-compilation toolchain.
- Software Development Kit (SDK).
- Custom application recipes.
- Custom system image.

### Custom Yocto Layer

A dedicated layer named `meta-energicore` will be created
to integrate the project-specific software and configuration.

Planned components include:

- Application recipes.
- Image recipes.
- systemd service configuration.
- Application dependencies.
- Target-specific configuration.

---

## 10. Embedded Linux Boot Architecture

<!-- energicore-architecture:start -->

[Detailed Embedded Linux Boot Sequence](docs/ARCHITECTURE.md#09-embedded-linux-boot-sequence)

<!-- energicore-architecture:end -->


The planned QEMU boot sequence is:

1. Virtual hardware initialization.
2. Linux kernel loading.
3. Kernel initialization.
4. Root filesystem mounting.
5. systemd initialization.
6. EnergiCore service startup.
7. Measurement and communication initialization.

Bootloader integration will be investigated separately
depending on the selected virtual machine configuration.

---

## 11. Multithreading Architecture

<!-- energicore-architecture:start -->

[Detailed Multithreading Architecture](docs/ARCHITECTURE.md#10-multithreading-architecture)

<!-- energicore-architecture:end -->


The application is intended to use multiple execution
threads for independent responsibilities.

Planned execution contexts include:

- Main application lifecycle.
- Measurement acquisition.
- Modbus TCP communication.
- Diagnostics and monitoring, where required.

Thread-safe data exchange will be implemented using
appropriate C++ synchronization mechanisms.

The design will consider:

- Race condition prevention.
- Mutex-based synchronization.
- Atomic operations where appropriate.
- Controlled thread lifecycle.
- Graceful application shutdown.
- Consistent measurement snapshots.

---

## 12. Technology Stack

| Technology | Purpose |
|------------|---------|
| C++17 | Embedded application development |
| Python | Simulation, supervision, and automation |
| Shell / Bash | Development and build automation |
| Git | Source code version control |
| GitHub | Remote repository and collaboration |
| VS Code | Source code editing |
| GCC / G++ | Native C/C++ compilation |
| CMake | Build configuration |
| Make / Ninja | Build execution |
| Yocto Project | Embedded Linux distribution generation |
| BitBake | Embedded Linux build engine |
| QEMU | ARM64 system emulation |
| Docker | Isolated build environment |
| libmodbus | Modbus TCP server implementation |
| PyModbus | Modbus TCP client implementation |
| GoogleTest | C++ unit testing |
| Pytest | Python integration testing |
| GDB | Native application debugging |
| GDB Multiarch | Cross-architecture debugging |
| Valgrind | Memory analysis |
| Wireshark | Network protocol analysis |
| systemd | Embedded application lifecycle |
| Clang-format | C/C++ code formatting |
| GitHub Actions | Planned continuous integration |

---

## 13. Repository Structure

The following structure represents the planned organization
of the repository.

```text
energicore/
├── .github/
│   └── workflows/
├── config/
├── docker/
├── docs/
├── include/
├── scripts/
├── simulation/
├── src/
├── tests/
├── yocto/
│   └── meta-energicore/
├── .clang-format
├── .gitignore
├── CMakeLists.txt
├── LICENSE
└── README.md
```

Directories and files will be populated progressively
throughout the development phases.

---

## 14. Development Environment Setup

### Reference Host Configuration

| Resource | Configuration |
|----------|---------------|
| Host architecture | x86-64 |
| Physical RAM | 16 GB |
| WSL2 logical CPUs | 6 |
| WSL2 memory limit | 10 GB |
| WSL2 swap | 4 GB |
| Development OS | Ubuntu 26.04 LTS |
| Yocto build container | Ubuntu 24.04 LTS |
| Target architecture | ARM64 |

These values describe the initial reference environment
and are not strict minimum requirements.

Yocto builds require significant disk space and memory.
Available host resources should be monitored throughout
the development process.

### WSL2 Configuration

Recommended reference `.wslconfig`:

```ini
[wsl2]
memory=10GB
processors=6
swap=4GB
```

### Native Development Dependencies

```bash
sudo apt update

sudo apt install -y \
    build-essential \
    cmake \
    ninja-build \
    pkg-config \
    git \
    gdb \
    gdb-multiarch \
    valgrind \
    clang-format \
    tree \
    qemu-system-arm \
    qemu-utils \
    libmodbus-dev \
    libgtest-dev \
    python3 \
    python3-venv \
    python3-pip
```

### Docker Verification

```bash
docker version
docker compose version
docker run --rm hello-world
docker run --rm ubuntu:24.04 cat /etc/os-release
```

### QEMU Verification

```bash
qemu-system-aarch64 --version
qemu-system-aarch64 -accel help
```

---

## 15. Reference Tool Versions

The following versions were verified during the initial
development environment setup.

| Tool | Version |
|------|---------|
| Git | 2.53.0 |
| GCC | 15.2.0 |
| G++ | 15.2.0 |
| GNU Make | 4.4.1 |
| CMake | 4.2.3 |
| Ninja | 1.13.2 |
| pkg-config | 2.5.1 |
| GDB | 17.1 |
| GDB Multiarch | 17.1 |
| Valgrind | 3.26.0 |
| Clang-format | 21.1.8 |
| Tree | 2.3.1 |
| QEMU | 10.2.1 |
| libmodbus | 3.1.11 |
| GoogleTest | 1.17.0 |
| Python | 3.14.4 |
| pip | 25.1.1 |
| Docker Engine | 29.7.2 |
| Docker Compose | 5.3.1 |

These are reference development versions rather than
mandatory dependency constraints.

Yocto and the target software will have their own
controlled dependency versions.

---

## 16. Native Build

Status: Planned.

The application will initially be built and tested on
the native x86-64 Linux development host using CMake
and Ninja.

Build instructions will be provided after the initial
C++ application and CMake configuration are implemented.

---

## 17. Cross-Compilation

Status: Planned.

The application will be cross-compiled from the x86-64
development host to the ARM64 target architecture.

The cross-compilation toolchain and target sysroot will
be provided through the Yocto build environment.

---

## 18. QEMU Simulation

Status: Emulator installed and verified.

The embedded Linux image will be executed on a virtual
ARM64 platform using QEMU System and TCG emulation.

Planned simulation capabilities include:

- Linux boot validation.
- Embedded application execution.
- Virtual network communication.
- Modbus TCP communication.
- Simulated electrical measurements.
- Remote debugging.
- Application lifecycle validation.

Target image boot and application execution have not
yet been implemented.

---

## 19. Testing and Validation

<!-- energicore-architecture:start -->

[Detailed Testing and Validation Architecture](docs/ARCHITECTURE.md#12-testing-and-validation-architecture)

<!-- energicore-architecture:end -->


The project will implement multiple testing levels.

| Test Level | Planned Tools |
|------------|---------------|
| Unit testing | GoogleTest |
| Integration testing | Python / Pytest |
| Communication testing | PyModbus |
| System testing | QEMU |
| Memory testing | Valgrind |
| Network analysis | Wireshark |
| Formatting validation | Clang-format |
| Regression testing | GitHub Actions |

Test results will be documented as features are implemented.

---

## 20. Debugging and Diagnostics

<!-- energicore-architecture:start -->

[Detailed Remote Debugging Architecture](docs/ARCHITECTURE.md#11-remote-debugging-architecture)

<!-- energicore-architecture:end -->


The planned debugging workflow includes:

- Native application debugging using GDB.
- Remote ARM64 debugging using GDB Multiarch.
- Target-side debugging using gdbserver.
- Memory leak detection using Valgrind.
- Linux system log inspection.
- systemd service diagnostics.
- Network packet analysis.
- Application error reporting.

Debugging procedures and troubleshooting examples will
be documented during application development.

---

## 21. Coding Standards

The project uses C++17 and a shared `.clang-format`
configuration.

Coding conventions include:

- LLVM-based formatting.
- Allman brace style.
- Four-space indentation.
- No tab indentation.
- Target line length of 100 characters.
- Consistent pointer and reference alignment.
- Consistent formatting across development environments.

The C++ language standard will also be enforced through
the future CMake build configuration.

---

## 22. Git Workflow

<!-- energicore-architecture:start -->

[Detailed Git Branching Workflow](docs/ARCHITECTURE.md#13-git-branching-workflow)

<!-- energicore-architecture:end -->


The project will use a structured Git workflow.

### Branch Strategy

| Branch | Purpose |
|--------|---------|
| main | Stable project versions |
| develop | Feature integration |
| feature/* | New feature development |
| fix/* | Bug fixes |
| docs/* | Documentation improvements |

### Commit Convention

Commits will use descriptive English messages following
a conventional commit style.

Examples:

- `chore: initialize project repository`
- `docs: add system architecture`
- `feat: implement voltage measurement`
- `test: add measurement unit tests`
- `fix: resolve communication timeout`
- `build: configure CMake build system`

Only project source files, configuration, tests,
and documentation should be committed.

Generated artifacts, build directories, virtual
environments, and sensitive files must remain excluded.

---

## 23. Continuous Integration and Delivery

<!-- energicore-architecture:start -->

[Detailed CI/CD Pipeline Architecture](docs/ARCHITECTURE.md#14-cicd-pipeline-architecture)

<!-- energicore-architecture:end -->


Status: Planned.

The future GitHub Actions pipeline will include:

- Source code checkout.
- Dependency installation.
- Code formatting validation.
- Native C++ compilation.
- Unit test execution.
- Integration test execution.
- Memory analysis where appropriate.
- Build artifact generation.
- Embedded Linux validation where resources permit.

---

## 24. Security Considerations

The project will consider:

- Input validation.
- Safe memory management.
- Secure configuration handling.
- Dependency version management.
- Least-privilege application execution.
- Controlled network exposure.
- Error handling and logging.
- Vulnerability monitoring.

Sensitive credentials and private keys must never
be committed to the repository.

EnergiCore is a learning and engineering demonstration
platform, not a certified industrial measurement device.

---

## 25. Project Roadmap

### Sprint 0 - Environment Setup

- [x] Development host verification
- [x] WSL2 resource configuration
- [x] Native development tools installation
- [x] Docker integration
- [x] QEMU installation
- [x] Local Git repository initialization
- [x] Git ignore configuration
- [x] C++ formatting configuration
- [x] Initial README documentation
- [x] Mermaid architecture diagrams
- [ ] Initial Git commit
- [ ] GitHub repository publication

### Sprint 1 - Embedded Application

- [ ] C++ project initialization
- [ ] Measurement data model
- [ ] Voltage and current simulation
- [ ] Active power calculation
- [ ] Energy consumption calculation

### Sprint 2 - Build System and Testing

- [ ] CMake configuration
- [ ] GoogleTest integration
- [ ] Unit testing

### Sprint 3 - Multithreading

- [ ] Measurement thread
- [ ] Thread-safe measurement storage
- [ ] Thread synchronization
- [ ] Graceful shutdown

### Sprint 4 - Industrial Communication

- [ ] Modbus TCP server
- [ ] Register mapping
- [ ] Python Modbus client
- [ ] Communication testing

### Sprint 5 - Debugging

- [ ] GDB debugging scenarios
- [ ] Memory analysis
- [ ] Fault injection

### Sprint 6 - Yocto Build Environment

- [ ] Docker build environment
- [ ] Poky and BitBake configuration
- [ ] Initial Linux image generation

### Sprint 7 - Custom Yocto Layer

- [ ] meta-energicore creation
- [ ] Layer configuration
- [ ] Custom image configuration

### Sprint 8 - Application Integration

- [ ] Application recipe
- [ ] ARM64 cross-compilation
- [ ] Application packaging
- [ ] Root filesystem integration

### Sprint 9 - QEMU and systemd

- [ ] ARM64 system boot
- [ ] Application service configuration
- [ ] Automatic application startup
- [ ] Virtual network validation

### Sprint 10 - Embedded Linux Platform

- [ ] Linux kernel configuration
- [ ] Virtual Device Tree analysis
- [ ] BSP concepts
- [ ] Bootloader investigation

### Sprint 11 - Automation and CI/CD

- [ ] Reproducible build scripts
- [ ] GitHub Actions pipeline
- [ ] Automated validation

### Sprint 12 - Final Validation

- [ ] System integration testing
- [ ] Monitoring dashboard demonstration
- [ ] Technical documentation completion
- [ ] Project release

---

## 26. Demonstration

Status: Planned.

Screenshots, measurement dashboards, simulation results,
and technical demonstrations will be added when the
corresponding features become available.

---

## 27. License

The project license will be selected before public
repository publication.

---

## 28. References

- Yocto Project: https://www.yoctoproject.org/
- Yocto Documentation: https://docs.yoctoproject.org/
- Linux Kernel: https://www.kernel.org/
- QEMU: https://www.qemu.org/
- Docker Documentation: https://docs.docker.com/
- CMake: https://cmake.org/
- Modbus Organization: https://www.modbus.org/
- libmodbus: https://libmodbus.org/
- PyModbus: https://pymodbus.readthedocs.io/
- GoogleTest: https://google.github.io/googletest/
- GDB: https://www.gnu.org/software/gdb/
- Valgrind: https://valgrind.org/
- Git: https://git-scm.com/

---

**EnergiCore - Embedded Linux, Industrial Communication
and Energy Monitoring.**

### Sprint 3 Documentation

- [Multithreading and Concurrency](docs/CONCURRENCY.md)

### Sprint 4 Documentation

- [Configuration, Logging and Data Persistence](docs/CONFIGURATION_PERSISTENCE.md)

### Sprint 5 Documentation

- [Embedded Linux and System Integration](docs/LINUX_SYSTEM_INTEGRATION.md)


### Sprint 6 Documentation

- [Yocto Project and BitBake](docs/YOCTO.md)
