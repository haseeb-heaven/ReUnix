/* ReUnix project code; not part of original Research Unix V7. */

#ifndef UMON_MONITOR_H
#define UMON_MONITOR_H

#include <stdbool.h>
#include <stdint.h>

#include "cpu.h"
#include "memory.h"
#include "network.h"
#include "process.h"
#include "sampler.h"
#include "storage.h"

typedef enum umon_tab {
    UMON_TAB_OVERVIEW = 0,
    UMON_TAB_CPU,
    UMON_TAB_MEMORY,
    UMON_TAB_PROCESSES,
    UMON_TAB_STORAGE,
    UMON_TAB_NETWORK,
    UMON_TAB_SYSTEM,
    UMON_TAB_COUNT
} umon_tab;

typedef struct umon_sys_info {
    char os_name[32];
    char os_version[32];
    char kernel_version[48];
    char hostname[48];
    char arch[24];
    char hw_summary[64];
    uint32_t uptime_seconds;
    uint32_t boot_time;
    bool boot_time_available;
} umon_sys_info;

typedef struct umon_context {
    umon_sampler sampler;
    umon_cpu_state cpu;
    umon_mem_state memory;
    umon_proc_list processes;
    umon_storage_state storage;
    umon_network_state network;
    umon_sys_info sys_info;

    umon_tab active_tab;
    int selected_proc_index;
    int32_t selected_proc_pid;
    int proc_scroll;
    char proc_filter[32];
    char status_banner[80];
    char active_user[32];
    bool caller_is_admin;
    int32_t caller_uid;
} umon_context;

void umonitor_init(umon_context *ctx, const char *active_user);
bool umonitor_sample(umon_context *ctx, uint64_t now_ms, bool force);

/* Backend hook implemented in backends/unix_kernel.c */
void umon_backend_read_sys_info(umon_sys_info *out_info);
int32_t umon_backend_caller_uid(void);

#endif
