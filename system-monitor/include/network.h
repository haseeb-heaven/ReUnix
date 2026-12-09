/* ReUnix project code; not part of original Research Unix V7. */

#ifndef UMON_NETWORK_H
#define UMON_NETWORK_H

#include <stdbool.h>
#include <stdint.h>

#include "sampler.h"

#define UMON_MAX_NET_IFACES 8

typedef struct umon_net_iface {
    char name[24];
    bool up;
    uint64_t rx_bytes;
    uint64_t tx_bytes;
    uint64_t rx_packets;
    uint64_t tx_packets;
    uint32_t rx_errors;
    uint32_t tx_errors;
    uint32_t rx_drops;
    uint32_t tx_drops;
    uint32_t rx_kib_s;
    uint32_t tx_kib_s;
} umon_net_iface;

typedef struct umon_network_state {
    bool available;
    bool initialized;
    char status_note[64];
    umon_net_iface ifaces[UMON_MAX_NET_IFACES];
    int count;
    uint64_t prev_rx_total;
    uint64_t prev_tx_total;
    uint32_t total_rx_kib_s;
    uint32_t total_tx_kib_s;
    umon_ring_u16 history;
} umon_network_state;

void umon_network_init(umon_network_state *state);
bool umon_network_update(umon_network_state *state, uint32_t dt_ms);

/* Backend hook implemented in backends/network_backend.c */
bool umon_backend_read_network(bool *out_available, char *out_note, int note_cap,
                               umon_net_iface *out_ifaces, int max_ifaces, int *out_count);

#endif
