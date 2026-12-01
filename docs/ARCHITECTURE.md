# EnergiCore Architecture

> Design baseline — proposed architecture, not an implementation or test report.

This document describes the planned system, development environment, runtime components and validation workflow. Native tools, Docker connectivity and QEMU installation have been verified; the target image and application are not yet implemented.

[Back to project README](../README.md)

## Contents

- [01. General System Architecture](#01-general-system-architecture)
- [02. Development Environment Architecture](#02-development-environment-architecture)
- [03. Software Component Architecture](#03-software-component-architecture)
- [04. Virtual Hardware Architecture](#04-virtual-hardware-architecture)
- [05. Modbus TCP Communication Architecture](#05-modbus-tcp-communication-architecture)
- [06. Modbus Request Response Sequence](#06-modbus-request-response-sequence)
- [07. Yocto Build Architecture](#07-yocto-build-architecture)
- [08. Yocto Layer Structure](#08-yocto-layer-structure)
- [09. Embedded Linux Boot Sequence](#09-embedded-linux-boot-sequence)
- [10. Multithreading Architecture](#10-multithreading-architecture)
- [11. Remote Debugging Architecture](#11-remote-debugging-architecture)
- [12. Testing and Validation Architecture](#12-testing-and-validation-architecture)
- [13. Git Branching Workflow](#13-git-branching-workflow)
- [14. CI/CD Pipeline Architecture](#14-cicd-pipeline-architecture)

## 01. General System Architecture

The monitoring client reads simulated electrical measurements from an ARM64 Linux target. Yocto is a build-time system, not a runtime layer.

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

## 02. Development Environment Architecture

Native development uses Ubuntu under WSL2. Docker Desktop supplies the Linux container engine; an Ubuntu 24.04 container isolates the planned Yocto build dependencies.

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

## 03. Software Component Architecture

The measurement provider is replaceable; the initial implementation is simulated. The register encoder reads a consistent snapshot rather than owning measurement logic.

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

## 04. Virtual Hardware Architecture

The virtual machine uses the QEMU virt platform and software CPU emulation. Exact devices depend on the selected Yocto machine configuration; electrical sensors are software-generated.

```mermaid
flowchart TB
 HOST["x86-64 host"] --> TCG["QEMU TCG instruction translation"]
 TCG --> CPU["Virtual AArch64 CPU"]
 subgraph VIRT["QEMU virt machine"]
  CPU --- RAM["Virtual RAM"]
  CPU --- GIC["Interrupt controller"]
  CPU --- UART["Serial console"]
  CPU --- DISK["Virtual block device"]
  CPU --- NIC["Virtual Ethernet device"]
 end
 DT["Virtual device tree"] --> KERNEL["ARM64 Linux kernel"]
 VIRT --> KERNEL
 KERNEL --> USER["Root filesystem and application"]
```

## 05. Modbus TCP Communication Architecture

Use a controlled local test network. A proposed non-privileged port is 1502, forwarded from loopback to the guest. The standard Modbus TCP port is 502.

```mermaid
flowchart LR
 CLIENT["Python / PyModbus client"] -->|127.0.0.1:1502| FWD["QEMU user-network port forwarding"]
 FWD -->|Guest TCP port 1502| NIC["Guest virtual Ethernet"]
 NIC --> STACK["Linux TCP/IP stack"] --> SERVER["C++ libmodbus server"]
 SERVER --> REG["Read-only input registers"]
 CAP["Host packet capture when supported"] -.-> FWD
```

## 06. Modbus Request Response Sequence

Illustrative read-input-registers transaction (function 04). Register addresses, scaling and error handling will be finalized in a protocol contract.

```mermaid
sequenceDiagram
 participant C as Python client
 participant S as Modbus TCP server
 participant R as Register encoder
 participant M as Snapshot store
 C->>S: Read input registers (FC04)
 alt Valid address and quantity
  S->>M: Read consistent snapshot
  M-->>S: Measurement snapshot
  S->>R: Encode snapshot
  R-->>S: 16-bit register values
  S-->>C: MBAP header and response PDU
 else Invalid register range
  S-->>C: Modbus exception response
 end
```

## 07. Yocto Build Architecture

BitBake resolves metadata and schedules tasks. The build container runs as a non-root user; source, downloads and caches are persisted outside disposable containers.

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

## 08. Yocto Layer Structure

Planned layout. Upstream layers are maintained separately. The application recipe declares build dependencies and installs the binary and service unit; image metadata selects runtime packages.

```mermaid
flowchart TB
 LAYER["yocto/meta-energicore"] --> CONF["conf/layer.conf"]
 LAYER --> APPS["recipes-apps/energicore"]
 APPS --> RECIPE["energicore recipe (.bb)"]
 APPS --> UNIT["files/energicore.service"]
 LAYER --> CORE["recipes-core/images"]
 CORE --> IMG["energicore-image.bb"]
 RECIPE --> DEP["CMake / libmodbus dependencies"]
 RECIPE --> PKG["EnergiCore runtime package"]
 UNIT --> PKG
 IMG --> PKG
```

## 09. Embedded Linux Boot Sequence

The initial QEMU configuration may directly load the Linux kernel. A bootloader is not assumed. The service starts once its declared dependencies are ready.

```mermaid
sequenceDiagram
 participant Q as QEMU
 participant K as Linux kernel
 participant I as systemd PID 1
 participant E as EnergiCore service
 Q->>K: Load kernel and boot parameters
 K->>K: Initialize devices and mount root filesystem
 K->>I: Start init process
 I->>I: Resolve unit dependencies
 I->>E: Start configured service
 E->>E: Load configuration and start workers
 E-->>I: Process status and logs
 I->>E: SIGTERM on service stop
 E->>E: Stop workers and release resources
```

## 10. Multithreading Architecture

One measurement worker publishes snapshots under a mutex. The network worker copies a snapshot under lock, then releases the lock before encoding or network I/O. Shutdown must unblock I/O and join workers.

```mermaid
flowchart TB
 MAIN["Main thread / lifecycle"] --> ACQ["Measurement thread"]
 MAIN --> NET["Communication thread"]
 ACQ --> CALC["Sample and calculate"] --> WRITE["Lock / publish / unlock"]
 WRITE --> STORE["Shared measurement snapshot"]
 STORE --> READ["Lock / copy / unlock"] --> ENCODE["Encode registers outside lock"] --> NET
 MAIN --> STOP["Atomic stop flag and I/O wakeup"]
 STOP -.-> ACQ
 STOP -.-> NET
 ACQ --> JOIN["Join workers on shutdown"]
 NET --> JOIN
```

## 11. Remote Debugging Architecture

The host uses matching unstripped ARM64 symbols and target sysroot. gdbserver runs inside the guest, using a local-only forwarded port during development.

```mermaid
flowchart LR
 IDE["VS Code debugger UI"] --> GDB["Host GDB Multiarch"]
 SYMBOLS["Matching ELF symbols and sysroot"] --> GDB
 GDB <-->|GDB remote protocol via local forwarding| GS["Guest gdbserver"]
 GS <--> APP["ARM64 EnergiCore process"]
 APP --> LOG["systemd journal"]
```

## 12. Testing and Validation Architecture

Native tests provide fast feedback. QEMU verifies integration and boot behavior, but cannot certify physical sensor accuracy or hardware timing.

```mermaid
flowchart TB
 SRC["Source changes"] --> FORMAT["Clang-format validation"]
 FORMAT --> BUILD["Native CMake build"]
 BUILD --> UNIT["GoogleTest unit tests"]
 BUILD --> MEM["Valgrind memory checks"]
 UNIT --> CROSS["Yocto ARM64 build"]
 CROSS --> BOOT["QEMU boot and service checks"]
 BOOT --> INT["Pytest / PyModbus integration tests"]
 INT --> FAULT["Timeout and invalid-request scenarios"]
 MEM --> REPORT["Validation report"]
 FAULT --> REPORT
```

## 13. Git Branching Workflow

Planned branch policy: feature and fix branches integrate into develop; reviewed releases merge into main. The current repository only has an unborn main branch until the first commit.

```mermaid
gitGraph
 commit id: "Initial documentation"
 branch develop
 checkout develop
 commit id: "Integration baseline"
 branch feature/measurement
 checkout feature/measurement
 commit id: "Measurement module"
 commit id: "Unit tests"
 checkout develop
 merge feature/measurement
 checkout main
 merge develop tag: "v0.1.0"
```

## 14. CI/CD Pipeline Architecture

The proposed pipeline runs lightweight native checks on changes. Resource-intensive Yocto jobs are separate and run only when suitable build resources and cache capacity are available.

```mermaid
flowchart TB
 EVENT["Push or pull request"] --> CHECKOUT["Checkout source"] --> DEPS["Install controlled dependencies"] --> FORMAT["Formatting check"] --> BUILD["Native CMake build"] --> TEST["Unit and integration tests"] --> PASS{All checks pass?}
 PASS -->|No| FAIL["Report failure"]
 PASS -->|Yes| ART["Publish test reports and artifacts"]
 ART --> GATE{Embedded build requested?}
 GATE -->|No| DONE["Complete native validation"]
 GATE -->|Yes| YOCTO["Resource-controlled Yocto build"] --> QEMU["QEMU smoke tests"] --> REPORT["Embedded validation report"]
```
