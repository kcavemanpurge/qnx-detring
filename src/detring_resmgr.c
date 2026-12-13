#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <pthread.h>
#include <sched.h>
#include <sys/iofunc.h>
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#include "detring.h"

static resmgr_connect_funcs_t connect_funcs;
static resmgr_io_funcs_t io_funcs;
static iofunc_attr_t attr;

static detring_frame_t ring[DETRING_SLOTS];
static uint32_t head;
static uint32_t tail;
static detring_stats_t stats;

static timer_t wd_timer;
static dispatch_t *dispatch_context;

static void arm_watchdog_ms(uint32_t timeout_ms) {
    struct itimerspec its;
    memset(&its, 0, sizeof(its));
    its.it_value.tv_sec = timeout_ms / 1000;
    its.it_value.tv_nsec = (timeout_ms % 1000) * 1000000L;
    timer_settime(wd_timer, 0, &its, NULL);
    stats.active_armed = timeout_ms > 0 ? 1 : 0;
}

static int watchdog_pulse_handler(message_context_t *ctp, int code,
                                  unsigned flags, void *handle) {
    (void)ctp;
    (void)code;
    (void)flags;
    (void)handle;
    if (stats.active_armed) {
        stats.watchdog_trips++;
        stats.active_armed = 0;
        fprintf(stderr,
                "[DETRING-SECURITY] ALERT: Client missed deadline; fail-safe tripped (trips=%llu)\n",
                (unsigned long long)stats.watchdog_trips);
    }
    return 0;
}

static int io_write(resmgr_context_t *ctp, io_write_t *msg, RESMGR_OCB_T *ocb) {
    int status = iofunc_write_verify(ctp, msg, ocb, NULL);
    if (status != EOK) {
        return status;
    }
    if (msg->i.nbytes != sizeof(detring_frame_t)) {
        return EINVAL;
    }

    detring_frame_t frame;
    if (resmgr_msgread(ctp, &frame, sizeof(frame), sizeof(msg->i)) < 0) {
        return errno;
    }

    uint32_t next_head = (head + 1) % DETRING_SLOTS;
    if (next_head == tail) {
        tail = (tail + 1) % DETRING_SLOTS;
        stats.overruns++;
    }

    ring[head] = frame;
    head = next_head;
    stats.total_writes++;

    _IO_SET_WRITE_NBYTES(ctp, sizeof(detring_frame_t));
    return _RESMGR_NPARTS(0);
}

static int io_read(resmgr_context_t *ctp, io_read_t *msg, RESMGR_OCB_T *ocb) {
    int status = iofunc_read_verify(ctp, msg, ocb, NULL);
    if (status != EOK) {
        return status;
    }
    if (msg->i.nbytes < sizeof(detring_frame_t)) {
        return EINVAL;
    }
    if (head == tail) {
        _IO_SET_READ_NBYTES(ctp, 0);
        return _RESMGR_NPARTS(0);
    }

    detring_frame_t out = ring[tail];
    tail = (tail + 1) % DETRING_SLOTS;
    stats.total_reads++;

    SETIOV(ctp->iov, &out, sizeof(out));
    _IO_SET_READ_NBYTES(ctp, sizeof(out));
    return _RESMGR_NPARTS(1);
}

static int io_devctl(resmgr_context_t *ctp, io_devctl_t *msg, RESMGR_OCB_T *ocb) {
    int status = iofunc_devctl_default(ctp, msg, ocb);
    if (status != _RESMGR_DEFAULT) {
        return status;
    }

    void *rx_data = _DEVCTL_DATA(msg->i);
    int nbytes = 0;

    switch (msg->i.dcmd) {
        case DCMD_DETRING_ARM_WD: {
            uint32_t timeout_ms = *(uint32_t *)rx_data;
            arm_watchdog_ms(timeout_ms);
            printf("[DETRING] Watchdog armed for %u ms\n", timeout_ms);
            break;
        }
        case DCMD_DETRING_KICK_WD:
            if (stats.active_armed) {
                arm_watchdog_ms(25);
            }
            break;
        case DCMD_DETRING_GET_STATS:
            memcpy(rx_data, &stats, sizeof(stats));
            nbytes = sizeof(stats);
            break;
        default:
            return ENOSYS;
    }

    memset(&msg->o, 0, sizeof(msg->o));
    msg->o.nbytes = nbytes;
    SETIOV(ctp->iov, &msg->o, sizeof(msg->o) + nbytes);
    return _RESMGR_NPARTS(1);
}

int main(void) {
    struct sched_param scheduler = { .sched_priority = 24 };
    pthread_setschedparam(pthread_self(), SCHED_FIFO, &scheduler);

    dispatch_context = dispatch_create_channel(-1, DISPATCH_FLAG_NOLOCK);
    if (!dispatch_context) {
        perror("dispatch_create_channel");
        return EXIT_FAILURE;
    }

    resmgr_attr_t resource_attributes;
    memset(&resource_attributes, 0, sizeof(resource_attributes));
    resource_attributes.nparts_max = 2;
    resource_attributes.msg_max_size = sizeof(detring_frame_t) + 64;

    iofunc_func_init(_RESMGR_CONNECT_NFUNCS, &connect_funcs,
                     _RESMGR_IO_NFUNCS, &io_funcs);
    io_funcs.read = io_read;
    io_funcs.write = io_write;
    io_funcs.devctl = io_devctl;

    iofunc_attr_init(&attr, S_IFNAM | 0660, 0, 0);
    if (resmgr_attach(dispatch_context, &resource_attributes,
                      DETRING_DEV_PATH, _FTYPE_ANY, 0,
                      &connect_funcs, &io_funcs, &attr) == -1) {
        perror("resmgr_attach");
        return EXIT_FAILURE;
    }

    pulse_attach(dispatch_context, MSG_FLAG_ALLOC_PULSE,
                 WATCHDOG_PULSE_CODE, watchdog_pulse_handler, NULL);

    int dispatch_coid = message_connect(dispatch_context, MSG_FLAG_SIDE_CHANNEL);
    if (dispatch_coid == -1) {
        perror("message_connect");
        return EXIT_FAILURE;
    }

    struct sigevent watchdog_event;
    SIGEV_PULSE_INIT(&watchdog_event, dispatch_coid, 25,
                     WATCHDOG_PULSE_CODE, 0);
    if (timer_create(CLOCK_MONOTONIC, &watchdog_event, &wd_timer) == -1) {
        perror("timer_create");
        return EXIT_FAILURE;
    }

    printf("[DETRING] Active at %s (SCHED_FIFO prio 24, slot_size=%zu)\n",
           DETRING_DEV_PATH, sizeof(detring_frame_t));

    dispatch_context_t *context = dispatch_context_alloc(dispatch_context);
    while (1) {
        context = dispatch_block(context);
        if (context) {
            dispatch_handler(context);
        }
    }
    return EXIT_SUCCESS;
}
