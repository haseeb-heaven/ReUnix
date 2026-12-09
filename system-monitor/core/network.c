/* ReUnix project code; not part of original Research Unix V7. */

#include "network.h"

#include <string.h>

void umon_network_init(umon_network_state *state)
{
    if (state == NULL) {
        return;
    }
    memset(state, 0, sizeof(*state));
    umon_ring_init(&state->history);
}

bool umon_network_update(umon_network_state *state, uint32_t dt_ms)
{
    bool avail = false;
    int count = 0;
    uint64_t rx_tot = 0ULL;
    uint64_t tx_tot = 0ULL;
    uint32_t sec_ms;

    if (state == NULL) {
        return false;
    }
    if (!umon_backend_read_network(&avail, state->status_note, sizeof(state->status_note),
                                   state->ifaces, UMON_MAX_NET_IFACES, &count)) {
        state->available = false;
        state->count = 0;
        return false;
    }
    if (count < 0) count = 0;
    if (count > UMON_MAX_NET_IFACES) count = UMON_MAX_NET_IFACES;
    state->available = avail;
    state->count = count;

    for (int i = 0; i < count; i++) {
        rx_tot += state->ifaces[i].rx_bytes;
        tx_tot += state->ifaces[i].tx_bytes;
    }

    sec_ms = dt_ms >= 250U ? dt_ms : 1000U;
    if (avail && state->initialized) {
        uint32_t d_rx_kib = (rx_tot >= state->prev_rx_total)
                                ? (uint32_t)((rx_tot - state->prev_rx_total) >> 10)
                                : 0U;
        uint32_t d_tx_kib = (tx_tot >= state->prev_tx_total)
                                ? (uint32_t)((tx_tot - state->prev_tx_total) >> 10)
                                : 0U;
        uint32_t tot_kib_s;
        state->total_rx_kib_s = d_rx_kib < 4000000U ? ((d_rx_kib * 1000U) / sec_ms) : d_rx_kib;
        state->total_tx_kib_s = d_tx_kib < 4000000U ? ((d_tx_kib * 1000U) / sec_ms) : d_tx_kib;
        tot_kib_s = state->total_rx_kib_s + state->total_tx_kib_s;
        umon_ring_push(&state->history,
                       (uint16_t)(tot_kib_s > 65535U ? 65535U : tot_kib_s));
    } else {
        state->initialized = avail;
        state->total_rx_kib_s = 0U;
        state->total_tx_kib_s = 0U;
        umon_ring_push(&state->history, 0U);
    }
    state->prev_rx_total = rx_tot;
    state->prev_tx_total = tx_tot;
    return true;
}
