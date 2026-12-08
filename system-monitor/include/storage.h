/* ReUnix project code; not part of original Research Unix V7.
 * Storage & disk I/O model inspired by AT&T SVR4 sadp/sar(1M). */

#ifndef UMON_STORAGE_H
#define UMON_STORAGE_H

#include <stdbool.h>
#include <stdint.h>

#include "sampler.h"

#define UMON_MAX_FILESYSTEMS 8

typedef struct umon_fs_info {
    char device[32];
    char mount_point[32];
    char fs_type[16];
    uint32_t total_kib;
    uint32_t used_kib;
    uint32_t free_kib;
    uint16_t used_pct;
    bool readonly;
} umon_fs_info;

typedef struct umon_disk_io {
    bool io_available;
    bool initialized;
    uint32_t prev_transfers;
    uint32_t prev_words;
    uint32_t total_reads_writes;
    uint32_t ops_per_sec;
    uint32_t kib_per_sec;
    umon_ring_u16 history;
} umon_disk_io;

typedef struct umon_storage_state {
    umon_fs_info filesystems[UMON_MAX_FILESYSTEMS];
    int fs_count;
    umon_disk_io io;
} umon_storage_state;

void umon_storage_init(umon_storage_state *state);
bool umon_storage_update(umon_storage_state *state, uint32_t dt_ms);

/* Backend hook implemented in backends/storage_backend.c */
bool umon_backend_read_storage(umon_fs_info *out_fs, int max_fs, int *out_count,
                               bool *out_io_available, uint32_t *out_transfers,
                               uint32_t *out_words);

#endif
