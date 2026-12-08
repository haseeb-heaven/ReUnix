/* ReUnix project code; not part of original Research Unix V7. */

#include <assert.h>
#include <stdio.h>

#include "storage.h"

int main(void)
{
    umon_storage_state st;

    umon_storage_init(&st);
    assert(umon_storage_update(&st, 1000U));
    assert(st.fs_count >= 1);
    assert(st.filesystems[0].total_kib > 0U);
    assert(st.filesystems[0].used_pct <= 100U);
    assert(st.io.history.count == 1);

    printf("umonitor test_storage passed (fs_count=%d, root=%u%%)\n",
           st.fs_count, (unsigned int)st.filesystems[0].used_pct);
    return 0;
}
