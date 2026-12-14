#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/neutrino.h>
#include <sys/syspage.h>
#include "detring.h"

int main(int argc, char **argv) {
    int json_output = argc >= 2 && strcmp(argv[1], "--json") == 0;
    const char *target = argc >= 3 ? argv[2] : "QEMU or hardware target";
    const char *toolchain = argc >= 4 ? argv[3] : "QNX gcc_ntox86_64";

    int fd = open(DETRING_DEV_PATH, O_RDWR);
    if (fd < 0) {
        perror("open /dev/detring");
        return EXIT_FAILURE;
    }

    uint64_t cycles_per_second = SYSPAGE_ENTRY(qtime)->cycles_per_sec;
    uint32_t timeout_ms = 25;
    devctl(fd, DCMD_DETRING_ARM_WD, &timeout_ms, sizeof(timeout_ms), NULL);

    double maximum_microseconds = 0.0;
    double total_microseconds = 0.0;
    const int iterations = 500;

    for (int index = 0; index < iterations; index++) {
        detring_frame_t tx = {
            .seq = (uint64_t)index,
            .tx_cycles = ClockCycles(),
            .client_pid = (uint32_t)getpid(),
            .flags = 0
        };
        detring_frame_t rx;

        if (write(fd, &tx, sizeof(tx)) != (ssize_t)sizeof(tx)) {
            perror("write");
            close(fd);
            return EXIT_FAILURE;
        }
        if (read(fd, &rx, sizeof(rx)) != (ssize_t)sizeof(rx)) {
            perror("read");
            close(fd);
            return EXIT_FAILURE;
        }

        devctl(fd, DCMD_DETRING_KICK_WD, NULL, 0, NULL);

        uint64_t elapsed = ClockCycles() - rx.tx_cycles;
        double microseconds =
            ((double)elapsed / (double)cycles_per_second) * 1000000.0;
        if (microseconds > maximum_microseconds) {
            maximum_microseconds = microseconds;
        }
        total_microseconds += microseconds;
    }

    double average_microseconds = total_microseconds / iterations;
    printf("[BENCH] %d deterministic frames | Avg RTT: %.2f us | Worst-case RTT: %.2f us\n",
           iterations, average_microseconds, maximum_microseconds);
    printf("[BENCH] Simulating client stall beyond 25ms watchdog deadline...\n");
    usleep(60000);

    detring_stats_t stats;
    devctl(fd, DCMD_DETRING_GET_STATS, &stats, sizeof(stats), NULL);
    if (json_output) {
        printf("{\"qnxVersion\":\"8.0\",\"target\":\"%s\",\"toolchain\":\"%s\","
               "\"iterations\":%d,\"averageRttUs\":%.6f,\"worstCaseRttUs\":%.6f,"
               "\"writes\":%llu,\"reads\":%llu,\"overruns\":%llu,\"watchdogTrips\":%llu}\n",
               target, toolchain, iterations, average_microseconds, maximum_microseconds,
               (unsigned long long)stats.total_writes,
               (unsigned long long)stats.total_reads,
               (unsigned long long)stats.overruns,
               (unsigned long long)stats.watchdog_trips);
    } else {
        printf("[BENCH] writes=%llu reads=%llu overruns=%llu watchdog_trips=%llu\n",
               (unsigned long long)stats.total_writes,
               (unsigned long long)stats.total_reads,
               (unsigned long long)stats.overruns,
               (unsigned long long)stats.watchdog_trips);
    }

    close(fd);
    return EXIT_SUCCESS;
}
