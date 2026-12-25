/* ReUnix project code; not part of original Research Unix V7. */

#include "memory.h"

#include <string.h>

#ifdef REUNIX_V7_TARGET
#include <v7_sys.h>
#include "reunix/v7_devices.h"

bool umon_backend_read_memory(umon_mem_state *out_state)
{
    struct reunix_mem_info minfo;
    struct reunix_cpu_stat cstat;
    int fd;
    int rc_mem;
    int rc_cpu;
    uint32_t page_kib;

    if (out_state == NULL) {
        return false;
    }
    fd = v7_open("/dev/fb0", V7_O_RDONLY);
    if (fd < 0) {
        out_state->available = false;
        return false;
    }
    rc_mem = v7_ioctl(fd, REUNIX_FB_IOCTL_GET_MEM_INFO, &minfo);
    rc_cpu = v7_ioctl(fd, REUNIX_FB_IOCTL_GET_CPU_STAT, &cstat);
    v7_close(fd);
    if (rc_mem != 0) {
        out_state->available = false;
        return false;
    }

    page_kib = minfo.page_size / 1024U;
    if (page_kib == 0U) {
        page_kib = 4U;
    }
    out_state->available = true;
    out_state->page_size = minfo.page_size;
    out_state->free_pages = minfo.free_pages;
    /* Report the kernel-managed (direct-mapped, non-reserved) pages as total
     * memory so total/used/free match REUNIX_FB_IOCTL_GET_MEM_INFO exactly.
     * Detected-but-not-kernel-usable RAM is reported separately. */
    {
        uint32_t total_pages = minfo.usable_pages;
        uint32_t free_pages = minfo.free_pages > total_pages ? total_pages : minfo.free_pages;
        uint32_t used_pages = minfo.used_pages;

        if (used_pages > total_pages - free_pages)
            used_pages = total_pages - free_pages;
        out_state->total_kib = total_pages * page_kib;
        out_state->free_kib = free_pages * page_kib;
        out_state->used_pages = used_pages;
        out_state->used_kib = used_pages * page_kib;
    }
    out_state->available_kib = out_state->free_kib;
    out_state->kernel_mem_available = (minfo.detected_pages > minfo.usable_pages);
    out_state->kernel_kib = out_state->kernel_mem_available
                                ? (minfo.detected_pages - minfo.usable_pages) * page_kib
                                : 0U;
    if (rc_cpu == 0 && cstat.swap_total_blocks > 0U) {
        out_state->swap_available = true;
        out_state->swap_total_kib = cstat.swap_total_blocks / 2U;
        out_state->swap_used_kib = (cstat.swap_total_blocks > cstat.swap_free_blocks)
                                       ? (cstat.swap_total_blocks - cstat.swap_free_blocks) / 2U
                                       : 0U;
    } else {
        out_state->swap_available = false;
        out_state->swap_total_kib = 0U;
        out_state->swap_used_kib = 0U;
    }
    {
        uint32_t u = out_state->used_kib;
        uint32_t t = out_state->total_kib;
        while (t > 40000000U) {
            u >>= 4;
            t >>= 4;
        }
        out_state->used_pct = (t > 0U) ? (uint16_t)((u * 100U) / t) : 0U;
    }
    return true;
}

#else

#include <unistd.h>
#ifdef __APPLE__
#include <mach/mach.h>
#include <sys/sysctl.h>
#endif

bool umon_backend_read_memory(umon_mem_state *out_state)
{
    if (out_state == NULL) {
        return false;
    }
#ifdef __APPLE__
    {
        uint64_t memsize = 0ULL;
        size_t len = sizeof(memsize);
        vm_size_t page_sz = 4096U;
        vm_statistics64_data_t vmstat;
        mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
        if (sysctlbyname("hw.memsize", &memsize, &len, NULL, 0) == 0 &&
            host_page_size(mach_host_self(), &page_sz) == KERN_SUCCESS &&
            host_statistics64(mach_host_self(), HOST_VM_INFO64,
                              (host_info64_t)&vmstat, &count) == KERN_SUCCESS) {
            uint64_t page_kib = (uint64_t)page_sz / 1024ULL;
            uint32_t free_k = (uint32_t)(vmstat.free_count * page_kib);
            uint32_t total_k = (uint32_t)(memsize / 1024ULL);
            uint32_t active_k = (uint32_t)((vmstat.active_count + vmstat.wire_count) * page_kib);
            out_state->available = true;
            out_state->page_size = (uint32_t)page_sz;
            out_state->total_kib = total_k;
            out_state->used_kib = active_k > total_k ? total_k : active_k;
            out_state->free_kib = free_k;
            out_state->available_kib = free_k + (uint32_t)(vmstat.inactive_count * page_kib);
            out_state->kernel_mem_available = true;
            out_state->kernel_kib = (uint32_t)(vmstat.wire_count * page_kib);
            out_state->free_pages = (uint32_t)vmstat.free_count;
            out_state->used_pages = (uint32_t)(vmstat.active_count + vmstat.wire_count);
            out_state->swap_available = false;
            out_state->used_pct = total_k > 0U
                                      ? (uint16_t)((out_state->used_kib * 100ULL) / total_k)
                                      : 0U;
            return true;
        }
    }
#endif
    {
        long pages = sysconf(_SC_PHYS_PAGES);
#ifdef _SC_AVPHYS_PAGES
        long av_pages = sysconf(_SC_AVPHYS_PAGES);
#else
        long av_pages = 0;
#endif
        long ps = sysconf(_SC_PAGESIZE);
        if (pages > 0 && ps > 0) {
            uint32_t pk = (uint32_t)(ps / 1024L);
            out_state->available = true;
            out_state->page_size = (uint32_t)ps;
            out_state->total_kib = (uint32_t)pages * pk;
            out_state->free_kib = av_pages > 0 ? (uint32_t)av_pages * pk : 0U;
            out_state->available_kib = out_state->free_kib;
            out_state->used_kib = out_state->total_kib - out_state->free_kib;
            out_state->free_pages = av_pages > 0 ? (uint32_t)av_pages : 0U;
            out_state->used_pages = (uint32_t)pages - out_state->free_pages;
            out_state->kernel_mem_available = false;
            out_state->swap_available = false;
            out_state->used_pct = out_state->total_kib > 0U
                                      ? (uint16_t)((out_state->used_kib * 100ULL) / out_state->total_kib)
                                      : 0U;
            return true;
        }
    }
    out_state->available = false;
    return false;
}

#endif
