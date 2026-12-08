/* ReUnix project code; not part of original Research Unix V7. */

#include <assert.h>
#include <stdio.h>

#include "memory.h"

int main(void)
{
    umon_mem_state mem;

    umon_memory_init(&mem);
    assert(umon_memory_update(&mem));
    assert(mem.available);
    assert(mem.total_kib > 0U);
    assert(mem.used_kib <= mem.total_kib);
    assert(mem.used_pct <= 100U);
    assert(mem.history.count == 1);

    printf("umonitor test_memory passed (total=%u MiB, used=%u MiB)\n",
           (unsigned int)(mem.total_kib / 1024U), (unsigned int)(mem.used_kib / 1024U));
    return 0;
}
