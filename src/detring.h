#ifndef DETRING_H
#define DETRING_H

#include <stdint.h>
#include <devctl.h>

#define DETRING_DEV_PATH "/dev/detring"
#define DETRING_SLOTS 64
#define DETRING_PAYLOAD_SZ 128
#define WATCHDOG_PULSE_CODE (_PULSE_CODE_MINAVAIL + 1)

typedef struct {
    uint64_t seq;
    uint64_t tx_cycles;
    uint32_t client_pid;
    uint32_t flags;
    uint8_t payload[DETRING_PAYLOAD_SZ];
} detring_frame_t;

typedef struct {
    uint64_t total_writes;
    uint64_t total_reads;
    uint64_t overruns;
    uint64_t watchdog_trips;
    uint32_t active_armed;
} detring_stats_t;

#define DETRING_CMD_BASE 100
#define DCMD_DETRING_ARM_WD __DIOT(_DCMD_MISC, DETRING_CMD_BASE + 1, uint32_t)
#define DCMD_DETRING_KICK_WD __DION(_DCMD_MISC, DETRING_CMD_BASE + 2)
#define DCMD_DETRING_GET_STATS __DIOF(_DCMD_MISC, DETRING_CMD_BASE + 3, detring_stats_t)

#endif
