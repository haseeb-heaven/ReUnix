/* ReUnix project code; not part of original Research Unix V7. */

#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#include "network.h"

#include <stdio.h>
#include <string.h>

#ifdef REUNIX_V7_TARGET

bool umon_backend_read_network(bool *out_available, char *out_note, int note_cap,
                               umon_net_iface *out_ifaces, int max_ifaces, int *out_count)
{
    (void)out_ifaces;
    (void)max_ifaces;
    if (out_available != NULL) {
        *out_available = false;
    }
    if (out_note != NULL && note_cap > 0) {
        snprintf(out_note, (size_t)note_cap,
                 "Unavailable: No network interface driver in ReUnix V7/x86");
    }
    if (out_count != NULL) {
        *out_count = 0;
    }
    return true;
}

#else

#include <ifaddrs.h>
#include <net/if.h>
#include <sys/socket.h>

bool umon_backend_read_network(bool *out_available, char *out_note, int note_cap,
                               umon_net_iface *out_ifaces, int max_ifaces, int *out_count)
{
    struct ifaddrs *ifap = NULL;
    int count = 0;

    if (out_ifaces == NULL || max_ifaces <= 0 || out_count == NULL) {
        return false;
    }
    if (getifaddrs(&ifap) != 0 || ifap == NULL) {
        if (out_available != NULL) {
            *out_available = false;
        }
        if (out_note != NULL && note_cap > 0) {
            snprintf(out_note, (size_t)note_cap, "Unavailable: getifaddrs failed");
        }
        *out_count = 0;
        return false;
    }

#if defined(AF_LINK)
#define UMON_LINK_ADDR_FAMILY AF_LINK
#elif defined(AF_PACKET)
#define UMON_LINK_ADDR_FAMILY AF_PACKET
#else
#define UMON_LINK_ADDR_FAMILY AF_UNSPEC
#endif

    for (struct ifaddrs *ifa = ifap; ifa != NULL && count < max_ifaces; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL || ifa->ifa_addr->sa_family != UMON_LINK_ADDR_FAMILY) {
            continue;
        }
        {
            umon_net_iface *dst = &out_ifaces[count++];
            memset(dst, 0, sizeof(*dst));
            snprintf(dst->name, sizeof(dst->name), "%s", ifa->ifa_name);
            dst->up = (ifa->ifa_flags & IFF_UP) != 0U;
#ifdef __APPLE__
            if (ifa->ifa_data != NULL) {
                const struct if_data *ifd = (const struct if_data *)ifa->ifa_data;
                dst->rx_bytes = ifd->ifi_ibytes;
                dst->tx_bytes = ifd->ifi_obytes;
                dst->rx_packets = ifd->ifi_ipackets;
                dst->tx_packets = ifd->ifi_opackets;
                dst->rx_errors = ifd->ifi_ierrors;
                dst->tx_errors = ifd->ifi_oerrors;
                dst->rx_drops = ifd->ifi_iqdrops;
            }
#endif
        }
    }
    freeifaddrs(ifap);
    if (out_available != NULL) {
        *out_available = (count > 0);
    }
    if (out_note != NULL && note_cap > 0) {
        snprintf(out_note, (size_t)note_cap, "%s",
                 count > 0 ? "Active" : "No network interfaces detected");
    }
    *out_count = count;
    return true;
}

#endif
