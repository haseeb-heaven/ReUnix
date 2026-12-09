/* ReUnix project code; not part of original Research Unix V7.
 * CPU utilization & load average collector (SVR4 sar/sadc delta model). */

#ifndef UMON_CPU_H
#define UMON_CPU_H

#include <stdbool.h>
#include <stdint.h>

#include "sampler.h"

#define UMON_MAX_CORES 16

typedef struct umon_cpu_ticks {
    uint32_t user_ticks;
    uint32_t nice_ticks;
    uint32_t sys_ticks;
    uint32_t idle_ticks;
} umon_cpu_ticks;

typedef struct umon_cpu_state {
    bool initialized;
    umon_cpu_ticks prev_total;
    umon_cpu_ticks prev_cores[UMON_MAX_CORES];
    int core_count;
    uint16_t total_pct;
    uint16_t user_pct;
    uint16_t sys_pct;
    uint16_t idle_pct;
    uint16_t core_pct[UMON_MAX_CORES];
    bool freq_available;
    uint32_t freq_mhz;
    uint16_t load_1m_x100;
    uint16_t load_5m_x100;
    uint16_t load_15m_x100;
    uint32_t runnable_procs;
    uint32_t total_procs;
    umon_ring_u16 history;
} umon_cpu_state;

void umon_cpu_init(umon_cpu_state *state);
void umon_cpu_compute_delta(const umon_cpu_ticks *prev, const umon_cpu_ticks *curr,
                            uint16_t *out_total_pct, uint16_t *out_user_pct,
                            uint16_t *out_sys_pct, uint16_t *out_idle_pct);
void umon_cpu_update_ewma(umon_cpu_state *state, uint32_t runnable, uint32_t dt_ms);
bool umon_cpu_update(umon_cpu_state *state, uint32_t dt_ms);

/* Backend hook implemented in backends/unix_kernel.c */
bool umon_backend_read_cpu(umon_cpu_ticks *out_total, umon_cpu_ticks *out_cores,
                           int max_cores, int *out_core_count, bool *out_freq_available,
                           uint32_t *out_freq_mhz, uint32_t *out_runnable,
                           uint32_t *out_total_procs);

#endif
