/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of vmstat(1) for the ReUnix V7 kernel. */

#include <stdio.h>

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
#include <v7_sys.h>
#include "reunix/v7_devices.h"

static int read_stats(struct reunix_mem_info *mi, struct reunix_cpu_stat *cs)
{
    int fd = v7_open("/dev/fb0", V7_O_RDONLY);
    int ok;

    if (fd < 0) {
        return 0;
    }
    ok = v7_ioctl(fd, REUNIX_FB_IOCTL_GET_MEM_INFO, mi) == 0 &&
         v7_ioctl(fd, REUNIX_FB_IOCTL_GET_CPU_STAT, cs) == 0;
    v7_close(fd);
    return ok;
}
#else
#include <unistd.h>
#endif

int main(void)
{
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
    struct reunix_mem_info mi;
    struct reunix_cpu_stat cs;

    if (!read_stats(&mi, &cs)) {
        fprintf(stderr, "vmstat: cannot read kernel statistics\n");
        return 1;
    }
    printf("procs    r: %u   total: %u\n", (unsigned int)cs.runnable_procs,
           (unsigned int)cs.total_procs);
    {
        unsigned int page_kib = mi.page_size / 1024U;
        printf("memory   detected: %u KiB   reserved: %u KiB   usable: %u KiB\n",
               (unsigned int)(mi.detected_pages * page_kib),
               (unsigned int)(mi.reserved_pages * page_kib),
               (unsigned int)(mi.usable_pages * page_kib));
        printf("memory   free: %u KiB   allocated: %u KiB\n",
               (unsigned int)(mi.free_pages * page_kib),
               (unsigned int)(mi.used_pages * page_kib));
    }
    printf("cpu      user: %u   sys: %u   idle: %u (ticks)\n",
           (unsigned int)cs.user_ticks, (unsigned int)cs.sys_ticks,
           (unsigned int)cs.idle_ticks);
    printf("swap     total: %u   free: %u (blocks)\n",
           (unsigned int)cs.swap_total_blocks, (unsigned int)cs.swap_free_blocks);
    printf("uptime   %u seconds\n", (unsigned int)cs.uptime_seconds);
    return 0;
#else
#if defined(_SC_PHYS_PAGES) && defined(_SC_PAGESIZE)
    long pages = sysconf(_SC_PHYS_PAGES);
    long page_size = sysconf(_SC_PAGESIZE);
#ifdef _SC_AVPHYS_PAGES
    long available = sysconf(_SC_AVPHYS_PAGES);
#else
    long available = 0;
#endif
    if (pages > 0 && page_size > 0) {
        printf("memory   total: %ld KiB   free: %ld KiB\n",
               pages * (page_size / 1024L),
               (available > 0 ? available : 0) * (page_size / 1024L));
    } else {
        printf("memory   unavailable on this host\n");
    }
#else
    printf("memory   unavailable on this host\n");
#endif
    printf("ReUnix kernel statistics are available only inside ReUnix.\n");
    return 0;
#endif
}
