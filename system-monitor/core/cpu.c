/* ReUnix project code; not part of original Research Unix V7.
 * Inspired by AT&T UNIX System V Release 4 sar(1) CPU utilization delta math. */

#include "cpu.h"

#include <string.h>

void umon_cpu_init(umon_cpu_state *state)
{
    if (state == NULL) {
        return;
    }
    memset(state, 0, sizeof(*state));
    state->core_count = 1;
    umon_ring_init(&state->history);
}

void umon_cpu_compute_delta(const umon_cpu_ticks *prev, const umon_cpu_ticks *curr,
                            uint16_t *out_total_pct, uint16_t *out_user_pct,
                            uint16_t *out_sys_pct, uint16_t *out_idle_pct)
{
    uint32_t du;
    uint32_t dn;
    uint32_t ds;
    uint32_t di;
    uint32_t total;

    if (prev == NULL || curr == NULL) {
        return;
    }
    du = (curr->user_ticks >= prev->user_ticks) ? (curr->user_ticks - prev->user_ticks) : 0U;
    dn = (curr->nice_ticks >= prev->nice_ticks) ? (curr->nice_ticks - prev->nice_ticks) : 0U;
    ds = (curr->sys_ticks >= prev->sys_ticks) ? (curr->sys_ticks - prev->sys_ticks) : 0U;
    di = (curr->idle_ticks >= prev->idle_ticks) ? (curr->idle_ticks - prev->idle_ticks) : 0U;
    total = du + dn + ds + di;

    if (total == 0U) {
        if (out_total_pct != NULL) *out_total_pct = 0U;
        if (out_user_pct != NULL) *out_user_pct = 0U;
        if (out_sys_pct != NULL) *out_sys_pct = 0U;
        if (out_idle_pct != NULL) *out_idle_pct = 100U;
        return;
    }

    {
        uint32_t u_part = du + dn;
        uint32_t s_part = ds;
        uint32_t i_part = di;
        uint32_t t_part = total;
        while (t_part > 40000000U) {
            u_part >>= 4;
            s_part >>= 4;
            i_part >>= 4;
            t_part >>= 4;
        }
        if (t_part == 0U) {
            t_part = 1U;
        }
        if (out_user_pct != NULL) {
            *out_user_pct = (uint16_t)((u_part * 100U) / t_part);
        }
        if (out_sys_pct != NULL) {
            *out_sys_pct = (uint16_t)((s_part * 100U) / t_part);
        }
        if (out_idle_pct != NULL) {
            *out_idle_pct = (uint16_t)((i_part * 100U) / t_part);
        }
        if (out_total_pct != NULL) {
            *out_total_pct = (uint16_t)(((u_part + s_part) * 100U) / t_part);
        }
    }
}

void umon_cpu_update_ewma(umon_cpu_state *state, uint32_t runnable, uint32_t dt_ms)
{
    uint32_t run_x100;
    uint32_t sec;
    if (state == NULL) {
        return;
    }
    run_x100 = runnable * 100U;
    sec = dt_ms >= 1000U ? (dt_ms / 1000U) : 1U;
    if (sec > 30U) {
        sec = 30U;
    }
    /* Integer EWMA approximation: load = load + (run - load) * sec / tau */
    state->load_1m_x100 = (uint16_t)(((uint32_t)state->load_1m_x100 * (60U - sec) +
                                      run_x100 * sec) / 60U);
    state->load_5m_x100 = (uint16_t)(((uint32_t)state->load_5m_x100 * (300U - sec) +
                                      run_x100 * sec) / 300U);
    state->load_15m_x100 = (uint16_t)(((uint32_t)state->load_15m_x100 * (900U - sec) +
                                       run_x100 * sec) / 900U);
}

bool umon_cpu_update(umon_cpu_state *state, uint32_t dt_ms)
{
    umon_cpu_ticks total;
    umon_cpu_ticks cores[UMON_MAX_CORES];
    int core_count = 1;
    bool freq_avail = false;
    uint32_t freq_mhz = 0U;
    uint32_t runnable = 0U;
    uint32_t total_procs = 0U;

    if (state == NULL) {
        return false;
    }
    memset(&total, 0, sizeof(total));
    memset(cores, 0, sizeof(cores));
    if (!umon_backend_read_cpu(&total, cores, UMON_MAX_CORES, &core_count, &freq_avail,
                               &freq_mhz, &runnable, &total_procs)) {
        return false;
    }
    if (core_count < 1) {
        core_count = 1;
    } else if (core_count > UMON_MAX_CORES) {
        core_count = UMON_MAX_CORES;
    }

    state->core_count = core_count;
    state->freq_available = freq_avail;
    state->freq_mhz = freq_mhz;
    state->runnable_procs = runnable;
    state->total_procs = total_procs;

    if (state->initialized) {
        umon_cpu_compute_delta(&state->prev_total, &total, &state->total_pct,
                               &state->user_pct, &state->sys_pct, &state->idle_pct);
        for (int i = 0; i < core_count; i++) {
            umon_cpu_compute_delta(&state->prev_cores[i], &cores[i], &state->core_pct[i],
                                   NULL, NULL, NULL);
        }
        umon_cpu_update_ewma(state, runnable, dt_ms);
        umon_ring_push(&state->history, state->total_pct);
    } else {
        state->initialized = true;
        state->idle_pct = 100U;
        state->load_1m_x100 = (uint16_t)(runnable * 100U);
        state->load_5m_x100 = state->load_1m_x100;
        state->load_15m_x100 = state->load_1m_x100;
        umon_ring_push(&state->history, 0U);
    }

    state->prev_total = total;
    for (int i = 0; i < core_count; i++) {
        state->prev_cores[i] = cores[i];
    }
    return true;
}
