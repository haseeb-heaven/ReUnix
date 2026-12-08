/* ReUnix project code; not part of original Research Unix V7. */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "process.h"

int main(void)
{
    umon_proc_list list;
    int filtered[UMON_MAX_PROCS];
    char reason[80];
    int match_count;

    /* Real CPU-tick delta math: 60 ticks in one second is 100%. */
    assert(umon_cpu_tenths_from_ticks(60U, 1000U) == 1000U);
    assert(umon_cpu_tenths_from_ticks(6U, 1000U) == 100U);
    assert(umon_cpu_tenths_from_ticks(0U, 1000U) == 0U);
    assert(umon_cpu_tenths_from_ticks(60U, 0U) == 0U);
    assert(umon_cpu_tenths_from_ticks(600U, 1000U) == 1000U);

    umon_process_init(&list);
    assert(umon_process_update(&list, 1000U));
    assert(list.count >= 1);

    /* Synthetic sort & filter test */
    list.count = 3;
    list.items[0].pid = 1;
    list.items[0].uid = 0;
    list.items[0].cpu_pct_tenths = 50U;
    list.items[0].mem_kib = 64U;
    snprintf(list.items[0].name, sizeof(list.items[0].name), "init");

    list.items[1].pid = 12;
    list.items[1].ppid = 5;
    list.items[1].uid = 1000;
    list.items[1].cpu_pct_tenths = 300U;
    list.items[1].mem_kib = 512U;
    snprintf(list.items[1].name, sizeof(list.items[1].name), "ude");

    list.items[2].pid = 25;
    list.items[2].ppid = 5;
    list.items[2].uid = 0;
    list.items[2].cpu_pct_tenths = 100U;
    list.items[2].mem_kib = 1024U;
    snprintf(list.items[2].name, sizeof(list.items[2].name), "sh");

    umon_process_sort(&list, UMON_SORT_CPU);
    assert(list.items[0].pid == 12);

    umon_process_sort(&list, UMON_SORT_MEM);
    assert(list.items[0].pid == 25);

    match_count = umon_process_filter(&list, "UD", filtered, UMON_MAX_PROCS);
    assert(match_count == 1);
    assert(list.items[filtered[0]].pid == 12);

    /* Permission checks: PID 1 protected, non-root cannot terminate root */
    umon_process_sort(&list, UMON_SORT_PID);
    assert(!umon_process_can_terminate(&list.items[0], 0, true, reason, sizeof(reason)));
    assert(!umon_process_can_terminate(&list.items[2], 1000, false, reason, sizeof(reason)));
    assert(umon_process_can_terminate(&list.items[1], 1000, false, reason, sizeof(reason)));

    /* Kernel processes and zombies are protected; ordinary children of init are not */
    {
        umon_proc_info p = list.items[1];
        p.ppid = 1;
        assert(umon_process_can_terminate(&p, 1000, true, reason, sizeof(reason)));
        p.is_kernel = true;
        assert(!umon_process_can_terminate(&p, 1000, true, reason, sizeof(reason)));
        p.is_kernel = false;
        p.state_char = 'Z';
        assert(!umon_process_can_terminate(&p, 1000, true, reason, sizeof(reason)));
    }

    /* Caller self-protection check */
    {
        umon_proc_info self_proc = list.items[1];
        self_proc.pid = umon_backend_caller_pid();
        self_proc.uid = 1000;
        assert(!umon_process_can_terminate(&self_proc, 1000, true, reason, sizeof(reason)));
    }

    printf("umonitor test_process passed\n");
    return 0;
}
