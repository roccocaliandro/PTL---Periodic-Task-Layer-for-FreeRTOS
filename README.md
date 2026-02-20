# PTL - Periodic Task Layer for FreeRTOS

> **A lightweight middleware for deadline-aware periodic task scheduling on top of FreeRTOS**

[![FreeRTOS](https://img.shields.io/badge/FreeRTOS-V202212.00-green)](https://www.freertos.org/)

[![Platform](https://img.shields.io/badge/Platform-Cortex--M3-blue)]()

## Overview

The **Periodic Task Layer (PTL)** extends FreeRTOS with first-class support for periodic real-time tasks.

PTL adds native support for **periodicity**, **deadlines**, and **overrun handling** as a thin middleware layer, enabling:

- Declaration of tasks with explicit **period (T)** and **deadline (D)**
- Automatic **job releases** at correct times
- Detection and handling of **deadline misses** and **period overruns**
- Three configurable **overrun policies**: SKIP, KILL, CATCH_UP

The design prioritizes **minimal kernel intrusion** for easy portability to different FreeRTOS ports.

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                      User Application                       │
│   ┌──────────┐  ┌──────────┐  ┌──────────┐                  │
│   │  Task A  │  │  Task B  │  │  Task C  │   (Job Bodies)   │
│   └────┬─────┘  └────┬─────┘  └────┬─────┘                  │
├────────┼─────────────┼─────────────┼────────────────────────┤
│        └─────────────┼─────────────┘                        │
│                      ▼                                      │
│   ┌──────────────────────────────────────┐                  │
│   │     PTL - Periodic Task Layer        │                  │
│   │  ┌────────────┐  ┌─────────────────┐ │                  │
│   │  │ Supervisor │  │ Generic Wrapper │ │                  │
│   │  │ (Releases) │  │ (Deadline Check)│ │                  │
│   │  └────────────┘  └─────────────────┘ │                  │
│   │  ┌─────────────────────────────────┐ │                  │
│   │  │     Trace System (Events)       │ │                  │
│   │  └─────────────────────────────────┘ │                  │
│   └──────────────────────────────────────┘                  │
├─────────────────────────────────────────────────────────────┤
│                  FreeRTOS Kernel                            │
│         (Priority-based Preemptive Scheduling)              │
└─────────────────────────────────────────────────────────────┘
```

---

## Prerequisites
- **ARM GCC Toolchain**: `arm-none-eabi-gcc` cross-compiler for Cortex-M bare-metal development.
- **QEMU**: System emulator for Cortex-M3 (`qemu-system-arm`).
- **Make**: Build automation tool.
- **Python 3** (optional): Required for configuration generation scripts.

#### MacOS Installation
```bash
brew install arm-none-eabi-gcc qemu
```
#### Ubuntu/Debian Installation
```bash
sudo apt update
sudo apt install gcc-arm-none-eabi qemu-system-arm
```
### Building
```bash
cd Project
make clean all
```
### Running on QEMU
```bash
make qemu_start
```
To run with GDB debugging enabled:
```bash
# Terminal 1: Start QEMU with debug server
make qemu_debug

# Terminal 2: Connect GDB client
make gdb_start
```

### Quick Demo

The default `main.c` demonstrates:

1. **Sensor task**: Normal periodic execution (10ms work, 100ms period)

2. **ImageProc task**: Intentionally exceeds deadline → KILL policy terminates it

3. **Logger task**: Runs late → SKIP policy allows completion, skips next release

## Testing

### Running All Tests

```bash
make tests
```
This executes the automated regression suite:
<<<<<<< HEAD
| Test                          | Description                                        |
| ----------------------------- | -------------------------------------------------- |
| `test_safety_limits.c`        | Validates PTL_Init() rejects invalid configs       |
| `test_policy_kill_trace.c`    | Verifies KILL policy terminates overrunning tasks  |
| `test_policy_skip_trace.c`    | Verifies SKIP policy skips releases during overrun |
| `test_policy_catchup_trace.c` | Verifies CATCH_UP marks missed and continues       |
| `test_production_check.c`     | Stress test with CPU overhead validation           |
| `test_mixed_trace.c`            | Mixed policies and task interactions               |
| `test_load_on_trace.c`        | High-frequency tasks, trace buffer wrap test       |
| `test_preemption.c`           | Validates priority-based preemption behavior       |
| `test_edge_minimal_gap.c`       | Tasks with minimal gap between execution and next release |

=======
| Test                          | Description                                                                 |
| :---------------------------- | :-------------------------------------------------------------------------- |
| `test_safety_limits.c`        | Validates PTL initialization safety by rejecting NULL or invalid configs.    |
| `test_policy_kill_trace.c`    | Verifies that the supervisor terminates tasks exceeding their period.       |
| `test_policy_skip_trace.c`    | Confirms that overrun tasks skip subsequent releases to avoid backlog.      |
| `test_policy_catchup_trace.c` | Validates that missed releases are marked and execution resumes correctly.  |
| `test_mixed_trace.c`          | Stress tests interactions between multiple concurrent overrun policies.      |
| `test_edge_minimal_gap.c`     | Evaluates timing jitter when task workload approaches 100% CPU utilization. |
| `test_production_check.c`     | Quantifies system overhead to ensure it remains below the 10% threshold.    |
| `test_load_on_trace.c`        | Stress tests circular trace buffer integrity with high-frequency events.    |
| `test_preemption.c`           | Validates priority-based preemption and task execution order consistency.   |
>>>>>>> 126f5ec257b0a482e03dfcc717ca71eee20cbf05

### Running a Single Test

```bash
make run_single_test ENTRY_POINT=Tests/test_policy_kill_trace.c
```

## Project Structure

```
group38/
├── README.md
├── Documentation.pdf         # Technical explanation for each file
├── .gitignore                # Git ignore rules
│
├── FreeRTOS/                 # FreeRTOS kernel
│   ├── include/
│   ├── portable/
│   └── *.c
│
└── Project/
    ├── FreeRTOSConfig.h      # FreeRTOS configuration + trace hooks
    ├── main.c                # Demo application
    ├── Makefile              # Build system
    ├── startup.c             # Cortex-M3 startup code
    ├── mps2_m3.ld            # Linker script
    │
    ├── PTL/                  # Periodic Task Layer
    │   ├── TIMING_MODEL.md   # Temporal guarantees and task scheduling analysis
    │   ├── include/
    │   │   ├── ptl.h         # Core API
    │   │   ├── ptl_events.h  # Event types
    │   │   └── ptl_trace.h   # Trace API
    │   └── Source/
    │       ├── ptl_scheduler.c  # Supervisor task
    │       ├── ptl_wrapper.c    # Task wrapper & init
    │       └── ptl_trace.c      # Trace system
    │
    ├── utils/                # Utility modules
    │   ├── uart.c/h          # UART driver
    │   └── burner.c/h        # CPU cycle burner
    │
    ├── Tests/                # Automated test suite
    │   └── test_*.c
    │
    └── Tools/                # Optional tools
        └── framework.py      # Config generator
```

## Authors
| Name | PoliTo Email |
|---|---|
| **Riccardo Bartolini** | s362034@studenti.polito.it |
| **Rocco Caliandro**  | s359509@studenti.polito.it |
| **Gianmarco Fabbri** | s361504@studenti.polito.it |
| **Davide Rossi** | s359504@studenti.polito.it |

---

### Group 38 - Real-Time Systems Project 2025/2026