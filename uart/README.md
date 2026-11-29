# vUART-16: Virtual UART Controller & Driver in C

A simulated 16-byte buffered UART (serial) hardware model and C17 device driver with fault injection, recovery logic, and an automated `pytest` + `ctypes` verification suite.

## Overview

Real hardware peripherals expose behavior through memory-mapped registers, bit masks, and bounded queues rather than high-level function calls. This project models that boundary in software:

* **Virtual Hardware (`src/vuart_hw.c`):** Simulates a 16-byte UART peripheral with `CTRL`, `STATUS`, `TX_DATA`, and `RX_DATA` registers, 16-byte TX/RX ring buffers, loopback mode, wire output logging, and fault-injection hooks (TX stall and RX overrun).
* **Device Driver (`src/vuart_drv.c`):** Encapsulates register bit manipulation behind a bus abstraction (`vuart_bus_t`), enforces bounded spin timeouts so stalled hardware cannot hang execution, surfaces overrun conditions, and implements reset/recovery (`vuart_recover`).
* **Simulation Bridge & Tests (`src/vuart_sim.c`, `tests/test_vuart.py`):** Exposes a C ABI wrapper (`vuart.dll`) driven by `pytest` and `ctypes` to verify normal transfers, FIFO boundaries, timeouts, and error recovery.

## Register Map

| Offset | Register | Access | Bit Layout & Behavior |
| :--- | :--- | :--- | :--- |
| `0x00` | `CTRL` | R/W | `Bit 0` (`ENABLE`): enable/disable device<br>`Bit 1` (`RESET`): reset FIFOs and sticky flags (auto-clears)<br>`Bit 2` (`LOOPBACK`): route TX bytes directly to RX FIFO |
| `0x04` | `STATUS` | RO | `Bit 0` (`READY`): device enabled<br>`Bit 1` (`TX_FULL`): TX FIFO at 16-byte capacity<br>`Bit 2` (`RX_AVAIL`): at least 1 byte in RX FIFO<br>`Bit 7` (`ERR_OVERRUN`): sticky RX FIFO overflow flag |
| `0x08` | `TX_DATA` | WO | Low 8 bits pushed into TX ring buffer |
| `0x0C` | `RX_DATA` | RO | Pops and returns next byte from RX ring buffer |

## Build and run the C smoke/fault test executable
mingw32-make.exe CC=gcc run

## Build vuart.dll and run the Python test suite
mingw32-make.exe CC=gcc test

## Project Layout

```text
vuart-driver/
├── Makefile
├── include/
│   ├── vuart_regs.h     # Register offsets, bit masks, and FIFO capacity
│   ├── vuart_hw.h       # Simulated hardware state and fault-injection API
│   ├── vuart_drv.h      # Public driver API and status/error codes
│   └── vuart_sim.h      # Exported C ABI wrapper for Python test harness
├── src/
│   ├── vuart_hw.c       # Hardware clock ticks, ring buffers, status sync
│   ├── vuart_drv.c      # Driver initialization, bounded polling, read/write, recovery
│   ├── vuart_sim.c      # DLL wrapper around hardware + driver instances
│   └── main.c           # Standalone C smoke and fault-recovery checks
└── tests/
    └── test_vuart.py    # Automated pytest + ctypes test suite
	
