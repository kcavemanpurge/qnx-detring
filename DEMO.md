# Detring demo capture

Record no more than three minutes and show real output. Do not show fabricated benchmark
numbers.

## 0:00-0:20 — Problem

Explain bounded telemetry, missed deadlines, and why a pulse watchdog belongs below the
application layer.

## 0:20-0:50 — Repository and source

Show `detring.h`, `detring_resmgr.c`, and `detring_bench.c`. Identify:

- `/dev/detring`
- `SCHED_FIFO`
- `resmgr_attach`
- `SIGEV_PULSE_INIT`
- `ClockCycles`

## 0:50-1:30 — Build and launch

In a sourced QNX SDP 8.0 shell:

```bash
make
scp detring_resmgr detring_bench qnxuser@<TARGET_IP>:/tmp/
```

Inside QEMU:

```bash
su root
/tmp/detring_resmgr &
```

## 1:30-2:20 — Benchmark

Run:

```bash
/tmp/detring_bench
```

Capture the actual average and worst-case latency, write/read/overrun counts, and watchdog
trip count.

## 2:20-3:00 — Impact

Explain that the 25 ms stall is intentional, the resource manager reports the fail-safe trip,
and the fixed ring prevents unbounded memory growth.
