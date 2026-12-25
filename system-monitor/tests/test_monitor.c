/* ReUnix project code; not part of original Research Unix V7. */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "monitor.h"

static void test_sampler_and_ring(void)
{
    umon_sampler sampler;
    umon_ring_u16 ring;
    umon_ring_stats stats;

    umon_sampler_init(NULL, 1000U);
    umon_sampler_init(&sampler, 100U);
    assert(sampler.interval_ms == 1000U);
    assert(umon_sampler_due(NULL, 0U) == false);
    assert(umon_sampler_due(&sampler, 0U) == true);
    umon_sampler_mark_sampled(&sampler, 1000U);
    umon_sampler_mark_sampled(NULL, 1000U);
    assert(sampler.sample_count == 1U);
    assert(umon_sampler_due(&sampler, 1500U) == false);
    assert(umon_sampler_due(&sampler, 1900U) == false);
    assert(umon_sampler_due(&sampler, 2000U) == true);
    assert(umon_sampler_due(&sampler, 500U) == false);
    umon_sampler_set_interval(NULL, 1000U);
    umon_sampler_set_interval(&sampler, 10U);
    assert(sampler.interval_ms == 250U);
    umon_sampler_set_interval(&sampler, 90000U);
    assert(sampler.interval_ms == 60000U);
    umon_sampler_set_interval(&sampler, 1000U);
    assert(sampler.interval_ms == 1000U);

    umon_ring_init(NULL);
    umon_ring_init(&ring);
    umon_ring_push(NULL, 10U);
    assert(umon_ring_get(NULL, 0) == 0U);
    assert(umon_ring_get(&ring, 0) == 0U);
    stats = umon_ring_compute_stats(NULL);
    stats = umon_ring_compute_stats(&ring);
    assert(stats.avg == 0U && stats.max == 0U);

    for (uint16_t i = 0; i < UMON_HISTORY_CAPACITY + 3U; i++) {
        umon_ring_push(&ring, (uint16_t)(i + 1U));
    }
    assert(ring.count == UMON_HISTORY_CAPACITY);
    assert(umon_ring_get(&ring, -1) == 0U);
    assert(umon_ring_get(&ring, (int)ring.count) == 0U);
    stats = umon_ring_compute_stats(&ring);
    assert(stats.max > stats.min);
    assert(stats.current == ring.samples[(ring.head + UMON_HISTORY_CAPACITY - 1U) %
                                         UMON_HISTORY_CAPACITY]);
}

static void test_context_lifecycle(void)
{
    umon_context ctx;

    umonitor_init(NULL, "root");
    memset(&ctx, 0xA5, sizeof(ctx));
    umonitor_init(&ctx, NULL);
    assert(strcmp(ctx.active_user, "root") == 0);
    assert(ctx.caller_is_admin == true);
    assert(ctx.selected_proc_index == -1);
    assert(ctx.selected_proc_pid == -1);
    assert(ctx.active_tab == UMON_TAB_OVERVIEW);

    assert(umonitor_sample(NULL, 1000U, true) == false);
    assert(umonitor_sample(&ctx, 1000U, true) == true);
    assert(umonitor_sample(&ctx, 1200U, false) == false);
    assert(umonitor_sample(&ctx, 2500U, false) == true);

    ctx.selected_proc_pid = 9999999;
    ctx.selected_proc_index = 0;
    assert(umonitor_sample(&ctx, 5000U, true) == true);
    assert(ctx.selected_proc_pid == -1 && ctx.selected_proc_index == -1);

    if (ctx.processes.count > 0) {
        ctx.selected_proc_pid = ctx.processes.items[0].pid;
        assert(umonitor_sample(&ctx, 7000U, true) == true);
        assert(ctx.selected_proc_pid == ctx.processes.items[0].pid);
    }

    umonitor_init(&ctx, "alice");
    assert(strcmp(ctx.active_user, "alice") == 0);
    assert(ctx.caller_is_admin == false);

}

int main(void)
{
    test_sampler_and_ring();
    test_context_lifecycle();
    printf("umonitor test_monitor passed\n");
    return 0;
}
