# Devpost submission draft

## Project title

Detring: Deterministic Watchdog & Ring-Buffer Resource Manager

## Tagline

A QNX 8.0 `/dev/detring` resource manager with bounded telemetry, pulse watchdog fail-safe,
and deterministic latency measurement.

## Category

Low-Level Software

## Short description

Detring is a QNX 8.0 resource manager that exposes `/dev/detring` through POSIX read/write
and custom devctl commands. It combines a fixed 64-slot ring buffer, SCHED_FIFO scheduling,
kernel pulse watchdog, and ClockCycles-based IPC benchmarking.

## Long description

Safety-critical and industrial systems need bounded telemetry delivery and an independent
fail-safe when a critical client misses its deadline.

Detring registers a real QNX pathname-space device, accepts fixed-size frames, stores them in
a bounded ring buffer, and exposes build-time statistics through devctl. The resource manager
runs with SCHED_FIFO priority 24 and uses a timer-to-pulse watchdog to detect missed client
deadline kicks.

The benchmark performs 500 write/read/devctl round trips and reports average and worst-case
latency with `ClockCycles()`. It then intentionally stalls beyond the 25 ms watchdog and
records the fail-safe trip.

The repository includes source, QNX build instructions, QEMU launch scripts, source validation,
and an under-three-minute demo script.

## Built with

QNX SDP 8.0

QNX Resource Manager Framework

C

QNX `devctl`

SCHED_FIFO

SIGEV_PULSE / pulse_attach

ClockCycles

QEMU

## Repository

https://github.com/kcavemanpurge/qnx-detring

## Evidence to explain in the submission

- `src/detring_resmgr.c`: `resmgr_attach`, read/write/devctl, pulse watchdog
- `src/detring_bench.c`: write/read round trips, `ClockCycles`, watchdog stall
- `src/detring.h`: 64-slot ring contract and devctl commands
- `Makefile`: QNX 8.0 `qcc` cross-build
- `README.md`: QEMU build and run sequence

## Required submission checklist

- Public repository
- MIT license visible at repository top
- Text description
- Public YouTube demo under three minutes
- Build/run instructions with QNX 8.0, target, and toolchain
- Category selected: Low-Level Software
- Real QEMU or hardware evidence
- Measured benchmark output
- No invented latency or watchdog-trip numbers
