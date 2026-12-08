/* ReUnix project code; not part of original Research Unix V7. */

#include "memory.h"

#include <string.h>

void umon_memory_init(umon_mem_state *state)
{
    if (state == NULL) {
        return;
    }
    memset(state, 0, sizeof(*state));
    umon_ring_init(&state->history);
}

bool umon_memory_update(umon_mem_state *state)
{
    umon_ring_u16 saved_hist;
    bool ok;

    if (state == NULL) {
        return false;
    }
    saved_hist = state->history;
    ok = umon_backend_read_memory(state);
    state->history = saved_hist;
    if (!ok) {
        return false;
    }
    umon_ring_push(&state->history, state->used_pct);
    return true;
}
