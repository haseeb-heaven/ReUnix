/* ReUnix project code; not part of original Research Unix V7. */

#include "process.h"

#include <stdio.h>
#include <string.h>

#ifdef REUNIX_V7_TARGET
#include <v7_sys.h>
#include "reunix/v7_devices.h"

static char v7_state_to_char(uint8_t st)
{
    switch (st) {
    case 1: return 'S'; /* SSLEEP */
    case 2: return 'W'; /* SWAIT */
    case 3: return 'R'; /* SRUN */
    case 4: return 'I'; /* SIDL */
    case 5: return 'Z'; /* SZOMB */
    case 6: return 'T'; /* SSTOP */
    default: return '?';
    }
}

bool umon_backend_read_processes(umon_proc_info *out_items, int max_items, int *out_count)
{
    struct reunix_proc_table ptable;
    int fd;
    int rc;
    int count;

    if (out_items == NULL || max_items <= 0 || out_count == NULL) {
        return false;
    }
    fd = v7_open("/dev/fb0", V7_O_RDONLY);
    if (fd < 0) {
        *out_count = 0;
        return false;
    }
    rc = v7_ioctl(fd, REUNIX_FB_IOCTL_GET_PROCS, &ptable);
    v7_close(fd);
    if (rc != 0) {
        *out_count = 0;
        return false;
    }

    count = (int)ptable.count;
    if (count > max_items) {
        count = max_items;
    }
    for (int i = 0; i < count; i++) {
        const struct reunix_proc_entry *src = &ptable.entries[i];
        umon_proc_info *dst = &out_items[i];
        memset(dst, 0, sizeof(*dst));
        dst->pid = src->pid;
        dst->ppid = src->ppid;
        dst->uid = src->uid;
        dst->gid = 0;
        dst->state_char = v7_state_to_char(src->state);
        dst->cpu_pct_tenths = 0U;
        dst->cpu_ticks_available = true;
        dst->cpu_ticks = src->utime_ticks + src->stime_ticks;
        dst->mem_kib = src->size_bytes / 1024U;
        dst->priority = src->pri;
        dst->threads_available = false;
        dst->threads = 1;
        dst->start_time = src->time;
        dst->is_kernel = (src->flags & 0x02) != 0; /* SSYS: scheduling/kernel proc */
        snprintf(dst->user_name, sizeof(dst->user_name), "%s",
                 src->uid == 0 ? "root" : "user");
        snprintf(dst->name, sizeof(dst->name), "%s", src->name);
    }
    *out_count = count;
    return true;
}

int32_t umon_backend_caller_pid(void)
{
    return (int32_t)v7_getpid();
}

bool umon_backend_kill_process(int32_t pid, int sig)
{
    if (pid <= 1 || pid == umon_backend_caller_pid()) {
        return false;
    }
    return v7_kill(pid, sig) == 0;
}

#else

#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#ifdef __APPLE__
#include <sys/sysctl.h>
#endif

bool umon_backend_read_processes(umon_proc_info *out_items, int max_items, int *out_count)
{
    if (out_items == NULL || max_items <= 0 || out_count == NULL) {
        return false;
    }

#ifdef __APPLE__
    {
        int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_ALL, 0};
        size_t len = 0;
        if (sysctl(mib, 4, NULL, &len, NULL, 0) == 0 && len > 0) {
            struct kinfo_proc buf[64];
            size_t cap = sizeof(buf);
            if (len > cap) {
                len = cap;
            }
            if (sysctl(mib, 4, buf, &len, NULL, 0) == 0) {
                int total = (int)(len / sizeof(struct kinfo_proc));
                int n = total > max_items ? max_items : total;
                for (int i = 0; i < n; i++) {
                    umon_proc_info *dst = &out_items[i];
                    memset(dst, 0, sizeof(*dst));
                    dst->pid = (int32_t)buf[i].kp_proc.p_pid;
                    dst->ppid = (int32_t)buf[i].kp_eproc.e_ppid;
                    dst->uid = (int32_t)buf[i].kp_eproc.e_ucred.cr_uid;
                    dst->gid = (int32_t)buf[i].kp_eproc.e_ucred.cr_groups[0];
                    dst->state_char = (buf[i].kp_proc.p_stat == SRUN) ? 'R' : 'S';
                    dst->cpu_pct_tenths = (uint16_t)(buf[i].kp_proc.p_estcpu > 100
                                                         ? 1000
                                                         : buf[i].kp_proc.p_estcpu * 10);
                    dst->mem_kib = 0U;
                    dst->priority = (int16_t)buf[i].kp_proc.p_priority;
                    dst->threads_available = false;
                    dst->threads = 1;
                    dst->start_time = (uint32_t)buf[i].kp_proc.p_starttime.tv_sec;
                    dst->is_kernel = (dst->pid == 0);
                    snprintf(dst->user_name, sizeof(dst->user_name), "%s",
                             dst->uid == 0 ? "root" : "user");
                    snprintf(dst->name, sizeof(dst->name), "%s", buf[i].kp_proc.p_comm);
                }
                *out_count = n;
                return true;
            }
        }
    }
#endif

    memset(&out_items[0], 0, sizeof(out_items[0]));
    out_items[0].pid = (int32_t)getpid();
    out_items[0].ppid = (int32_t)getppid();
    out_items[0].uid = (int32_t)getuid();
    out_items[0].gid = (int32_t)getgid();
    out_items[0].state_char = 'R';
    out_items[0].threads_available = false;
    out_items[0].threads = 1;
    out_items[0].is_kernel = false;
    snprintf(out_items[0].user_name, sizeof(out_items[0].user_name), "%s",
             out_items[0].uid == 0 ? "root" : "user");
    snprintf(out_items[0].name, sizeof(out_items[0].name), "ude-host");
    *out_count = 1;
    return true;
}

int32_t umon_backend_caller_pid(void)
{
    return (int32_t)getpid();
}

bool umon_backend_kill_process(int32_t pid, int sig)
{
    if (pid <= 1 || pid == umon_backend_caller_pid()) {
        return false;
    }
    return kill((pid_t)pid, sig) == 0;
}

#endif
