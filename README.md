# Detring

Detring is a deterministic ring-buffer resource manager for QNX SDP 8.0. It exposes
`/dev/detring`, measures bounded IPC latency with `ClockCycles()`, and fails closed when a
critical client misses a pulse watchdog deadline.

## Category

Low-Level Software

## QNX 8.0 evidence

- `/dev/detring` registered with `resmgr_attach`
- POSIX `read`, `write`, and custom `devctl`
- fixed 64-slot ring buffer
- `SCHED_FIFO` priority 24
- kernel timer converted to pulse delivery
- `pulse_attach` watchdog handler
- `ClockCycles()` benchmark
- bounded overwrite behavior with overruns
- hardware deadline stall test

## Build

Use an enabled QNX SDP 8.0 development shell:

```bash
source ~/qnx800/qnxsdp-env.sh
make
```

The default Makefile cross-builds for `gcc_ntox86_64` QEMU. To build for another QNX
architecture, set `CFLAGS` appropriately.

## Run in QEMU

```bash
mkqnximage --run
```

Inside the target, create a directory and copy both binaries:

```bash
scp detring_resmgr detring_bench qnxuser@<TARGET_IP>:/tmp/
```

Inside QNX:

```bash
su root
/tmp/detring_resmgr &
/tmp/detring_bench
```

## Expected benchmark

The bench performs 500 write/read/devctl round trips, reports average and worst-case
microseconds, then intentionally sleeps beyond the 25 ms watchdog. The watchdog trip and
fail-safe state are printed to the resource-manager terminal.

Exact timing depends on the QEMU or physical target. Submit measured output rather than
fabricating values.

For machine-readable evidence:

```bash
/tmp/detring_bench --json "QNX 8.0 QEMU" gcc_ntox86_64
```

The benchmark writes one JSON object containing target, toolchain, iteration count,
average/worst-case RTT, ring counts, and watchdog trip count. The frontend rejects
template data and partial reports without changing the displayed metrics.

## Host-side validation

The repository includes a dependency-free source validator:

```bash
make check
```

It verifies that the low-level implementation contains the required QNX APIs and build
evidence.

On Windows with QEMU 11.1 or newer:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\verify-host.ps1
```

## Repository files

- `src/detring.h` - packet, statistics, and devctl contracts
- `src/detring_resmgr.c` - resource manager and watchdog
- `src/detring_bench.c` - deterministic benchmark and hang test
- `Makefile` - QNX cross-build
