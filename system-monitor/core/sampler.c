/* ReUnix project code; not part of original Research Unix V7.
 * Inspired by AT&T UNIX System V Release 4 sadc/sar sampling architecture. */

#include "sampler.h"

#include <string.h>

void umon_sampler_init(umon_sampler *sampler, uint32_t interval_ms)
{
    if (sampler == NULL) {
        return;
    }
    sampler->interval_ms = interval_ms >= 250U ? interval_ms : 1000U;
    sampler->last_sample_ms = 0ULL;
    sampler->sample_count = 0U;
}

void umon_sampler_set_interval(umon_sampler *sampler, uint32_t interval_ms)
{
    if (sampler == NULL) {
        return;
    }
    if (interval_ms < 250U) {
        interval_ms = 250U;
    } else if (interval_ms > 60000U) {
        interval_ms = 60000U;
    }
    sampler->interval_ms = interval_ms;
}

bool umon_sampler_due(const umon_sampler *sampler, uint64_t now_ms)
{
    if (sampler == NULL) {
        return false;
    }
    if (sampler->sample_count == 0U) {
        return true;
    }
    return (now_ms >= sampler->last_sample_ms) &&
           ((now_ms - sampler->last_sample_ms) >= (uint64_t)sampler->interval_ms);
}

void umon_sampler_mark_sampled(umon_sampler *sampler, uint64_t now_ms)
{
    if (sampler == NULL) {
        return;
    }
    sampler->last_sample_ms = now_ms;
    sampler->sample_count++;
}

void umon_ring_init(umon_ring_u16 *ring)
{
    if (ring == NULL) {
        return;
    }
    memset(ring, 0, sizeof(*ring));
}

void umon_ring_push(umon_ring_u16 *ring, uint16_t value)
{
    if (ring == NULL) {
        return;
    }
    ring->samples[ring->head] = value;
    ring->head = (ring->head + 1) % UMON_HISTORY_CAPACITY;
    if (ring->count < UMON_HISTORY_CAPACITY) {
        ring->count++;
    }
}

uint16_t umon_ring_get(const umon_ring_u16 *ring, int chronological_index)
{
    int start;
    int idx;
    if (ring == NULL || chronological_index < 0 || chronological_index >= ring->count) {
        return 0U;
    }
    start = (ring->count < UMON_HISTORY_CAPACITY) ? 0 : ring->head;
    idx = (start + chronological_index) % UMON_HISTORY_CAPACITY;
    return ring->samples[idx];
}

umon_ring_stats umon_ring_compute_stats(const umon_ring_u16 *ring)
{
    umon_ring_stats stats;
    uint32_t sum = 0U;
    memset(&stats, 0, sizeof(stats));
    if (ring == NULL || ring->count <= 0) {
        return stats;
    }
    stats.min = 0xFFFFU;
    for (int i = 0; i < ring->count; i++) {
        uint16_t v = umon_ring_get(ring, i);
        if (v < stats.min) {
            stats.min = v;
        }
        if (v > stats.max) {
            stats.max = v;
        }
        sum += (uint32_t)v;
        stats.current = v;
    }
    stats.avg = (uint16_t)(sum / (uint32_t)ring->count);
    return stats;
}
