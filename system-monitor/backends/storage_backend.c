/* ReUnix project code; not part of original Research Unix V7. */

#include "storage.h"

#include <stdio.h>
#include <string.h>

#ifdef REUNIX_V7_TARGET
#include <v7_sys.h>
#include "reunix/v7_devices.h"

bool umon_backend_read_storage(umon_fs_info *out_fs, int max_fs, int *out_count,
                               bool *out_io_available, uint32_t *out_transfers,
                               uint32_t *out_words)
{
    struct reunix_mount_table mtable;
    struct reunix_cpu_stat cstat;
    int fd;
    int rc_mnt;
    int rc_cpu;
    int n;

    if (out_fs == NULL || max_fs <= 0 || out_count == NULL) {
        return false;
    }
    fd = v7_open("/dev/fb0", V7_O_RDONLY);
    if (fd < 0) {
        *out_count = 0;
        return false;
    }
    rc_mnt = v7_ioctl(fd, REUNIX_FB_IOCTL_GET_MOUNTS, &mtable);
    rc_cpu = v7_ioctl(fd, REUNIX_FB_IOCTL_GET_CPU_STAT, &cstat);
    v7_close(fd);
    if (rc_mnt != 0) {
        *out_count = 0;
        return false;
    }

    n = (int)mtable.count;
    if (n > max_fs) {
        n = max_fs;
    }
    for (int i = 0; i < n; i++) {
        const struct reunix_mount_entry *src = &mtable.entries[i];
        umon_fs_info *dst = &out_fs[i];
        uint32_t used_blk = src->total_blocks > src->free_blocks
                                ? (src->total_blocks - src->free_blocks)
                                : 0U;
        memset(dst, 0, sizeof(*dst));
        snprintf(dst->device, sizeof(dst->device), "hd0(%u,%u)",
                 (unsigned int)((src->dev >> 8) & 0xffU),
                 (unsigned int)(src->dev & 0xffU));
        snprintf(dst->mount_point, sizeof(dst->mount_point), "%s",
                 i == 0 ? "/" : (i == 1 ? "/usr" : "/mnt"));
        snprintf(dst->fs_type, sizeof(dst->fs_type), "v7fs");
        /* V7 blocks are 512 bytes (1/2 KiB) */
        dst->total_kib = src->total_blocks / 2U;
        dst->free_kib = src->free_blocks / 2U;
        dst->used_kib = used_blk / 2U;
        {
            uint32_t u = dst->used_kib;
            uint32_t t = dst->total_kib;
            while (t > 40000000U) {
                u >>= 4;
                t >>= 4;
            }
            dst->used_pct = t > 0U ? (uint16_t)((u * 100U) / t) : 0U;
        }
        dst->readonly = (src->readonly != 0U);
    }
    *out_count = n;

    if (out_io_available != NULL) {
        *out_io_available = (rc_cpu == 0);
    }
    if (out_transfers != NULL && rc_cpu == 0) {
        *out_transfers = cstat.disk_transfers[0] + cstat.disk_transfers[1] + cstat.disk_transfers[2];
    }
    if (out_words != NULL && rc_cpu == 0) {
        *out_words = cstat.disk_words[0] + cstat.disk_words[1] + cstat.disk_words[2];
    }
    return true;
}

#else

#include <sys/statvfs.h>

bool umon_backend_read_storage(umon_fs_info *out_fs, int max_fs, int *out_count,
                               bool *out_io_available, uint32_t *out_transfers,
                               uint32_t *out_words)
{
    struct statvfs vfs;
    if (out_fs == NULL || max_fs <= 0 || out_count == NULL) {
        return false;
    }
    if (out_io_available != NULL) {
        *out_io_available = false;
    }
    if (out_transfers != NULL) {
        *out_transfers = 0U;
    }
    if (out_words != NULL) {
        *out_words = 0U;
    }
    if (statvfs("/", &vfs) != 0) {
        *out_count = 0;
        return false;
    }
    {
        uint64_t fsz = (uint64_t)(vfs.f_frsize > 0 ? vfs.f_frsize : vfs.f_bsize);
        uint64_t tot_k = ((uint64_t)vfs.f_blocks * fsz) / 1024ULL;
        uint64_t free_k = ((uint64_t)vfs.f_bavail * fsz) / 1024ULL;
        uint64_t used_k = tot_k > free_k ? (tot_k - free_k) : 0ULL;
        memset(&out_fs[0], 0, sizeof(out_fs[0]));
        snprintf(out_fs[0].device, sizeof(out_fs[0].device), "root");
        snprintf(out_fs[0].mount_point, sizeof(out_fs[0].mount_point), "/");
        snprintf(out_fs[0].fs_type, sizeof(out_fs[0].fs_type), "posix");
        out_fs[0].total_kib = (uint32_t)tot_k;
        out_fs[0].free_kib = (uint32_t)free_k;
        out_fs[0].used_kib = (uint32_t)used_k;
        out_fs[0].used_pct = tot_k > 0ULL ? (uint16_t)((used_k * 100ULL) / tot_k) : 0U;
        out_fs[0].readonly = (vfs.f_flag & ST_RDONLY) != 0;
        *out_count = 1;
    }
    return true;
}

#endif
