/* ReUnix project code; not part of original Research Unix V7.
 * Inspired by AT&T UNIX System V Release 4 sadc/sar sampling architecture. */

#ifndef UMON_SAMPLER_H
#define UMON_SAMPLER_H

#include <stdbool.h>
#include <stdint.h>

#define UMON_HISTORY_CAPACITY 60

typedef struct umon_ring_u16 {
    uint16_t samples[UMON_HISTORY_CAPACITY];
    int count;
    int head;
} umon_ring_u16;

typedef struct umon_ring_stats {
    uint16_t current;
    uint16_t min;
    uint16_t max;
    uint16_t avg;
} umon_ring_stats;

typedef struct umon_sampler {
    uint32_t interval_ms;
    uint64_t last_sample_ms;
    uint32_t sample_count;
} umon_sampler;

void umon_sampler_init(umon_sampler *sampler, uint32_t interval_ms);
void umon_sampler_set_interval(umon_sampler *sampler, uint32_t interval_ms);
bool umon_sampler_due(const umon_sampler *sampler, uint64_t now_ms);
void umon_sampler_mark_sampled(umon_sampler *sampler, uint64_t now_ms);

void umon_ring_init(umon_ring_u16 *ring);
void umon_ring_push(umon_ring_u16 *ring, uint16_t value);
uint16_t umon_ring_get(const umon_ring_u16 *ring, int chronological_index);
umon_ring_stats umon_ring_compute_stats(const umon_ring_u16 *ring);

#endif
