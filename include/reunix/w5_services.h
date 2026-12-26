/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Shared kernel/userland ABI for Workstream 5 system services:
 * W5 multiplexed syscall (73), device inventory, resource limits,
 * PC speaker audio device (/dev/pcaudio, char major 12) and
 * parallel printer device (/dev/lp, char major 13).
 */

#ifndef REUNIX_W5_SERVICES_H
#define REUNIX_W5_SERVICES_H

#ifdef REUNIX_KERNEL
typedef unsigned int w5_u32;
#else
#include <stdint.h>
typedef uint32_t w5_u32;
#endif

#define REUNIX_W5_SYSCALL 73

#define W5_OP_DEVINFO    0
#define W5_OP_POWER      1
#define W5_OP_GETRLIMIT  2
#define W5_OP_SETRLIMIT  3
#define W5_OP_GETPROCS   4

#define W5_POWER_OFF     0
#define W5_POWER_RESET   1

#define W5_RLIMIT_NOFILE 1
#define W5_RLIMIT_NPROC  2
#define W5_RLIMIT_FSIZE  3

#define W5_DEV_MAX 16

struct w5_device {
    char name[16];
    char cls[12];
    w5_u32 present;
    w5_u32 major;
    w5_u32 minor;
    char detail[48];
};

struct w5_devinfo {
    w5_u32 count;
    struct w5_device dev[W5_DEV_MAX];
};

struct w5_req {
    w5_u32 op;
    w5_u32 a0;
    w5_u32 a1;
    w5_u32 a2;
    void *buf;
    w5_u32 len;
    w5_u32 out[4];
};

/* /dev/pcaudio ioctls (PC speaker tone generator). */
#define PCAUDIO_IOCTL_SET_FREQ 0x6101
#define PCAUDIO_IOCTL_STOP     0x6102
#define PCAUDIO_IOCTL_GET_STATE 0x6103

struct pcaudio_state {
    w5_u32 active;
    w5_u32 freq_hz;
    w5_u32 divisor;
    w5_u32 ticks_played;
};

/* /dev/lp ioctls (PC parallel printer port, polled). */
#define LP_IOCTL_STATUS 0x6201

struct lp_status {
    w5_u32 present;
    w5_u32 ready;
    w5_u32 paper_end;
    w5_u32 selected;
    w5_u32 error;
    w5_u32 raw_status;
    w5_u32 bytes_written;
};

#endif
