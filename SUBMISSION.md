# Detring

## Problem

Safety-critical real-time systems need bounded telemetry delivery and a visible fail-safe
when a critical client stops responding. A normal application timer is not sufficient when
the system must prove process deadline behavior independently.

## Solution

Detring is a QNX 8.0 resource manager that combines a fixed-size ring, pulse watchdog,
custom devctl interface, and worst-case latency benchmark.

## QNX-specific implementation

- `resmgr_attach` publishes `/dev/detring`
- `SCHED_FIFO` sets resource-manager priority
- `ClockCycles` measures real target latency
- `timer_create`, `SIGEV_PULSE_INIT`, and `pulse_attach` implement the watchdog
- `iofunc` handlers implement POSIX read/write/devctl behavior
- fixed ring memory is bounded to 64 frames

## Impact

Detring provides a small reusable pattern for robotics, medical, industrial, and automotive
systems that require watchdog ownership, bounded buffers, measurable IPC, and fail-safe
alerts.

## Demo

The three-minute demo should show QNX 8.0 QEMU, resource-manager startup, 500 benchmark
iterations, the watchdog stall test, and the observed `watchdog_trips` result.
