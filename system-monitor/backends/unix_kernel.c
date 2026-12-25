/* ReUnix project code; not part of original Research Unix V7. */

#include "monitor.h"

#include <stdio.h>
#include <string.h>

#ifdef REUNIX_V7_TARGET
#include <v7_sys.h>
#include "reunix/v7_devices.h"

static bool v7_fb_ioctl(int request, void *arg)
{
    int fd = v7_open("/dev/fb0", V7_O_RDONLY);
    int rc;
    if (fd < 0) {
        return false;
    }
    rc = v7_ioctl(fd, request, arg);
    v7_close(fd);
    return rc == 0;
}

bool umon_backend_read_cpu(umon_cpu_ticks *out_total, umon_cpu_ticks *out_cores,
                           int max_cores, int *out_core_count, bool *out_freq_available,
                           uint32_t *out_freq_mhz, uint32_t *out_runnable,
                           uint32_t *out_total_procs)
{
    struct reunix_cpu_stat cstat;
    if (out_total == NULL || !v7_fb_ioctl(REUNIX_FB_IOCTL_GET_CPU_STAT, &cstat)) {
        return false;
    }
    out_total->user_ticks = cstat.user_ticks;
    out_total->nice_ticks = cstat.nice_ticks;
    out_total->sys_ticks = cstat.sys_ticks;
    out_total->idle_ticks = cstat.idle_ticks;
    if (out_cores != NULL && max_cores >= 1) {
        out_cores[0] = *out_total;
    }
    if (out_core_count != NULL) {
        *out_core_count = 1;
    }
    if (out_freq_available != NULL) {
        *out_freq_available = false;
    }
    if (out_freq_mhz != NULL) {
        *out_freq_mhz = 0U;
    }
    if (out_runnable != NULL) {
        *out_runnable = cstat.runnable_procs;
    }
    if (out_total_procs != NULL) {
        *out_total_procs = cstat.total_procs;
    }
    return true;
}

void umon_backend_read_sys_info(umon_sys_info *out_info)
{
    struct reunix_cpu_stat cstat;
    struct reunix_mem_info minfo;
    if (out_info == NULL) {
        return;
    }
    memset(out_info, 0, sizeof(*out_info));
    snprintf(out_info->os_name, sizeof(out_info->os_name), "ReUnix");
    snprintf(out_info->os_version, sizeof(out_info->os_version), "0.0.4");
    snprintf(out_info->kernel_version, sizeof(out_info->kernel_version), "Research Unix V7 (IA-32)");
    snprintf(out_info->hostname, sizeof(out_info->hostname), "reunix-x86");
    snprintf(out_info->arch, sizeof(out_info->arch), "i386 (IA-32)");

    if (v7_fb_ioctl(REUNIX_FB_IOCTL_GET_CPU_STAT, &cstat)) {
        out_info->uptime_seconds = cstat.uptime_seconds;
        out_info->boot_time = cstat.boot_time;
        out_info->boot_time_available = (cstat.boot_time > 0U);
    }
    if (v7_fb_ioctl(REUNIX_FB_IOCTL_GET_MEM_INFO, &minfo)) {
        uint32_t mib = (minfo.usable_pages * (minfo.page_size / 1024U)) / 1024U;
        snprintf(out_info->hw_summary, sizeof(out_info->hw_summary),
                 "IA-32 PC, %u MiB usable RAM, Bochs VBE FB", (unsigned int)mib);
    } else {
        snprintf(out_info->hw_summary, sizeof(out_info->hw_summary), "IA-32 PC");
    }
}

int32_t umon_backend_caller_uid(void)
{
    return (int32_t)v7_getuid();
}

#else

#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach/mach.h>
#include <sys/sysctl.h>
#endif

static uint64_t host_boot_epoch = 0ULL;

static void copy_bounded(char *dst, size_t cap, const char *src)
{
    size_t len = strlen(src);
    if (len >= cap) {
        len = cap - 1U;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

bool umon_backend_read_cpu(umon_cpu_ticks *out_total, umon_cpu_ticks *out_cores,
                           int max_cores, int *out_core_count, bool *out_freq_available,
                           uint32_t *out_freq_mhz, uint32_t *out_runnable,
                           uint32_t *out_total_procs)
{
    if (out_total == NULL) {
        return false;
    }
    memset(out_total, 0, sizeof(*out_total));
    if (out_freq_available != NULL) {
        *out_freq_available = false;
    }
    if (out_freq_mhz != NULL) {
        *out_freq_mhz = 0U;
    }
    if (out_runnable != NULL) {
        *out_runnable = 1U;
    }
    if (out_total_procs != NULL) {
        *out_total_procs = 1U;
    }

#ifdef __APPLE__
    {
        natural_t num_cpus = 0;
        processor_info_array_t cpu_info = NULL;
        mach_msg_type_number_t num_cpu_info = 0;
        kern_return_t kr = host_processor_info(mach_host_self(), PROCESSOR_CPU_LOAD_INFO,
                                               &num_cpus, &cpu_info, &num_cpu_info);
        if (kr == KERN_SUCCESS && cpu_info != NULL) {
            int count = (int)num_cpus;
            if (count > max_cores) {
                count = max_cores;
            }
            for (int i = 0; i < (int)num_cpus; i++) {
                uint32_t u = (uint32_t)cpu_info[i * CPU_STATE_MAX + CPU_STATE_USER];
                uint32_t n = (uint32_t)cpu_info[i * CPU_STATE_MAX + CPU_STATE_NICE];
                uint32_t s = (uint32_t)cpu_info[i * CPU_STATE_MAX + CPU_STATE_SYSTEM];
                uint32_t id = (uint32_t)cpu_info[i * CPU_STATE_MAX + CPU_STATE_IDLE];
                out_total->user_ticks += u;
                out_total->nice_ticks += n;
                out_total->sys_ticks += s;
                out_total->idle_ticks += id;
                if (out_cores != NULL && i < count) {
                    out_cores[i].user_ticks = u;
                    out_cores[i].nice_ticks = n;
                    out_cores[i].sys_ticks = s;
                    out_cores[i].idle_ticks = id;
                }
            }
            if (out_core_count != NULL) {
                *out_core_count = count > 0 ? count : 1;
            }
            vm_deallocate(mach_task_self(), (vm_address_t)cpu_info,
                          (vm_size_t)num_cpu_info * sizeof(integer_t));
            return true;
        }
    }
#endif
    {
        struct timespec ts;
        if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
            out_total->user_ticks = (uint32_t)(ts.tv_sec * 100L + ts.tv_nsec / 10000000L);
            out_total->idle_ticks = out_total->user_ticks * 3U;
        }
        if (out_cores != NULL && max_cores >= 1) {
            out_cores[0] = *out_total;
        }
        if (out_core_count != NULL) {
            *out_core_count = 1;
        }
        return true;
    }
}

void umon_backend_read_sys_info(umon_sys_info *out_info)
{
    struct utsname uts;
    if (out_info == NULL) {
        return;
    }
    memset(out_info, 0, sizeof(*out_info));
    snprintf(out_info->os_name, sizeof(out_info->os_name), "ReUnix");
    snprintf(out_info->os_version, sizeof(out_info->os_version), "Host");
    if (uname(&uts) == 0) {
        snprintf(out_info->kernel_version, sizeof(out_info->kernel_version), "%.20s %.24s",
                 uts.sysname, uts.release);
        copy_bounded(out_info->hostname, sizeof(out_info->hostname), uts.nodename);
        copy_bounded(out_info->arch, sizeof(out_info->arch), uts.machine);
    } else {
        snprintf(out_info->kernel_version, sizeof(out_info->kernel_version), "POSIX Host");
        snprintf(out_info->hostname, sizeof(out_info->hostname), "localhost");
        snprintf(out_info->arch, sizeof(out_info->arch), "host");
    }
    snprintf(out_info->hw_summary, sizeof(out_info->hw_summary), "Host %s", out_info->arch);
#ifdef __APPLE__
    {
        struct timeval bt;
        size_t len = sizeof(bt);
        int mib[2] = {CTL_KERN, KERN_BOOTTIME};
        if (sysctl(mib, 2, &bt, &len, NULL, 0) == 0 && bt.tv_sec > 0) {
            time_t now = time(NULL);
            out_info->boot_time = (uint32_t)bt.tv_sec;
            out_info->boot_time_available = true;
            if (now > bt.tv_sec) {
                out_info->uptime_seconds = (uint32_t)(now - bt.tv_sec);
            }
            host_boot_epoch = (uint64_t)bt.tv_sec;
        }
    }
#else
    (void)host_boot_epoch;
#endif
}

int32_t umon_backend_caller_uid(void)
{
    return (int32_t)getuid();
}

#endif
