/* ReUnix project code; not part of original Research Unix V7.
 * Inspired by AT&T UNIX System V Release 4 sadp/sar(1M) disk metrics. */

#include "storage.h"

#include <string.h>

void umon_storage_init(umon_storage_state *state)
{
    if (state == NULL) {
        return;
    }
    memset(state, 0, sizeof(*state));
    umon_ring_init(&state->io.history);
}

bool umon_storage_update(umon_storage_state *state, uint32_t dt_ms)
{
    bool io_avail = false;
    uint32_t transfers = 0U;
    uint32_t words = 0U;
    int fs_count = 0;

    if (state == NULL) {
        return false;
    }
    if (!umon_backend_read_storage(state->filesystems, UMON_MAX_FILESYSTEMS, &fs_count,
                                   &io_avail, &transfers, &words)) {
        return false;
    }
    if (fs_count < 0) fs_count = 0;
    if (fs_count > UMON_MAX_FILESYSTEMS) fs_count = UMON_MAX_FILESYSTEMS;
    state->fs_count = fs_count;
    state->io.io_available = io_avail;

    if (io_avail) {
        uint32_t sec_ms = dt_ms >= 250U ? dt_ms : 1000U;
        if (state->io.initialized) {
            uint32_t d_xfer = (transfers >= state->io.prev_transfers)
                                  ? (transfers - state->io.prev_transfers)
                                  : 0U;
            uint32_t d_words = (words >= state->io.prev_words)
                                   ? (words - state->io.prev_words)
                                   : 0U;
            uint32_t d_kib = d_words >> 8; /* 4 bytes per word -> /256 = KiB */
            state->io.ops_per_sec = d_xfer < 4000000U ? ((d_xfer * 1000U) / sec_ms)
                                                      : (d_xfer / (sec_ms / 1000U > 0U ? sec_ms / 1000U : 1U));
            state->io.kib_per_sec = d_kib < 4000000U ? ((d_kib * 1000U) / sec_ms)
                                                     : (d_kib / (sec_ms / 1000U > 0U ? sec_ms / 1000U : 1U));
            umon_ring_push(&state->io.history,
                           (uint16_t)(state->io.kib_per_sec > 65535U ? 65535U : state->io.kib_per_sec));
        } else {
            state->io.initialized = true;
            umon_ring_push(&state->io.history, 0U);
        }
        state->io.total_reads_writes = transfers;
        state->io.prev_transfers = transfers;
        state->io.prev_words = words;
    } else if (state->fs_count > 0) {
        umon_ring_push(&state->io.history, state->filesystems[0].used_pct);
    }
    return true;
}
