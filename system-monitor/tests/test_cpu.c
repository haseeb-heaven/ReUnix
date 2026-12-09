/* ReUnix project code; not part of original Research Unix V7. */

#include <assert.h>
#include <stdio.h>

#include "cpu.h"

int main(void)
{
    umon_cpu_state state;
    umon_cpu_ticks prev = {100U, 10U, 40U, 850U};
    umon_cpu_ticks curr = {150U, 10U, 60U, 880U};
    uint16_t tot = 0U, usr = 0U, sys = 0U, idl = 0U;
    umon_ring_stats stats;

    umon_cpu_init(&state);
    umon_cpu_compute_delta(&prev, &curr, &tot, &usr, &sys, &idl);
    assert(usr == 50U);
    assert(sys == 20U);
    assert(idl == 30U);
    assert(tot == 70U);

    /* Zero-delta safety */
    umon_cpu_compute_delta(&curr, &curr, &tot, &usr, &sys, &idl);
    assert(tot == 0U && idl == 100U);

    /* EWMA & ring buffer */
    umon_cpu_update_ewma(&state, 2U, 1000U);
    assert(state.load_1m_x100 > 0U);

    assert(umon_cpu_update(&state, 1000U));
    assert(umon_cpu_update(&state, 1000U));
    stats = umon_ring_compute_stats(&state.history);
    assert(state.history.count == 2);
    assert(stats.max <= 100U);

    printf("umonitor test_cpu passed\n");
    return 0;
}
