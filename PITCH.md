# Detring — 90-second pitch

“Detring is a deterministic ring-buffer watchdog for QNX 8.0.

It exposes `/dev/detring` as a real QNX resource manager and gives clients POSIX
read/write plus custom devctl commands. A fixed 64-slot ring provides bounded memory,
while a kernel-backed pulse timer fails closed when a critical client misses its deadline.

The benchmark performs 500 write/read cycles and measures average and worst-case latency
with `ClockCycles()`. It also deliberately stalls a client beyond the 25-millisecond
watchdog deadline and proves that the resource manager tripped the fail-safe.

This is the kind of primitive that robotics, medical, industrial, and automotive systems
need: a small, measurable building block that combines real-time scheduling, bounded
delivery, watchdog supervision, and QNX resource-manager behavior.”
