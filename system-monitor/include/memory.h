/* ReUnix project code; not part of original Research Unix V7. */

#ifndef UMON_MEMORY_H
#define UMON_MEMORY_H

#include <stdbool.h>
#include <stdint.h>

#include "sampler.h"

typedef struct umon_mem_state {
    bool available;
    uint32_t total_kib;
    uint32_t used_kib;
    uint32_t free_kib;
    uint32_t available_kib;
    bool kernel_mem_available;
    uint32_t kernel_kib;
    uint32_t page_size;
    uint32_t free_pages;
    uint32_t used_pages;
    bool swap_available;
    uint32_t swap_total_kib;
    uint32_t swap_used_kib;
    uint16_t used_pct;
    umon_ring_u16 history;
} umon_mem_state;

void umon_memory_init(umon_mem_state *state);
bool umon_memory_update(umon_mem_state *state);

/* Backend hook implemented in backends/memory_backend.c */
bool umon_backend_read_memory(umon_mem_state *out_state);

#endif
