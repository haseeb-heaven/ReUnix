/* ReUnix project code; not part of original Research Unix V7.
 * Process sorting, filtering, and permission checks inspired by AT&T SVR4 ps(1). */

#include "process.h"

#include <stdio.h>
#include <string.h>

/* V7 clock frequency (os/kernel/h/param.h). */
#define UMON_HZ 60U

static bool str_contains_ci(const char *text, const char *needle)
{
    size_t nlen;
    if (needle == NULL || needle[0] == '\0') {
        return true;
    }
    if (text == NULL) {
        return false;
    }
    nlen = strlen(needle);
    for (size_t s = 0; text[s] != '\0'; s++) {
        size_t i = 0;
        while (i < nlen && text[s + i] != '\0') {
            char a = text[s + i];
            char b = needle[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
            if (a != b) break;
            i++;
        }
        if (i == nlen) {
            return true;
        }
    }
    return false;
}

void umon_process_init(umon_proc_list *list)
{
    if (list == NULL) {
        return;
    }
    memset(list, 0, sizeof(*list));
    list->sort_mode = UMON_SORT_CPU;
}

static bool proc_comes_before(const umon_proc_info *a, const umon_proc_info *b,
                              umon_proc_sort_mode mode)
{
    if (mode == UMON_SORT_CPU) {
        if (a->cpu_pct_tenths != b->cpu_pct_tenths) {
            return a->cpu_pct_tenths > b->cpu_pct_tenths;
        }
        return a->pid < b->pid;
    }
    if (mode == UMON_SORT_MEM) {
        if (a->mem_kib != b->mem_kib) {
            return a->mem_kib > b->mem_kib;
        }
        return a->pid < b->pid;
    }
    return a->pid < b->pid;
}

void umon_process_sort(umon_proc_list *list, umon_proc_sort_mode mode)
{
    if (list == NULL) {
        return;
    }
    list->sort_mode = mode;
    for (int i = 1; i < list->count; i++) {
        umon_proc_info key = list->items[i];
        int j = i - 1;
        while (j >= 0 && proc_comes_before(&key, &list->items[j], mode)) {
            list->items[j + 1] = list->items[j];
            j--;
        }
        list->items[j + 1] = key;
    }
}

uint16_t umon_cpu_tenths_from_ticks(uint32_t delta_ticks, uint32_t dt_ms)
{
    uint32_t max_ticks;
    uint32_t value;

    if (dt_ms == 0U) {
        return 0U;
    }
    /* Keep the multiplication inside 32 bits: at most HZ * dt_ms / 1000
     * ticks can have run, so the product is bounded by HZ * dt_ms * 1000. */
    if (dt_ms > 60000U) {
        dt_ms = 60000U;
    }
    max_ticks = (UMON_HZ * dt_ms) / 1000U;
    if (delta_ticks > max_ticks) {
        delta_ticks = max_ticks;
    }
    value = (delta_ticks * 1000000U) / (UMON_HZ * dt_ms);
    return value > 1000U ? 1000U : (uint16_t)value;
}

bool umon_process_update(umon_proc_list *list, uint32_t dt_ms)
{
    int count = 0;
    if (list == NULL) {
        return false;
    }
    if (!umon_backend_read_processes(list->items, UMON_MAX_PROCS, &count)) {
        return false;
    }
    if (count < 0) count = 0;
    if (count > UMON_MAX_PROCS) count = UMON_MAX_PROCS;
    list->count = count;

    /* Per-process CPU% comes from real CPU-tick deltas between samples. */
    for (int i = 0; i < count; i++) {
        umon_proc_info *item = &list->items[i];
        if (!item->cpu_ticks_available) {
            continue;
        }
        item->cpu_pct_tenths = 0U;
        for (int p = 0; p < list->prev_count; p++) {
            if (list->prev_pid[p] == item->pid) {
                uint32_t delta = item->cpu_ticks >= list->prev_ticks[p]
                                     ? item->cpu_ticks - list->prev_ticks[p]
                                     : 0U;
                item->cpu_pct_tenths = umon_cpu_tenths_from_ticks(delta, dt_ms);
                break;
            }
        }
    }
    for (int i = 0; i < count; i++) {
        list->prev_pid[i] = list->items[i].pid;
        list->prev_ticks[i] = list->items[i].cpu_ticks;
    }
    list->prev_count = count;

    umon_process_sort(list, list->sort_mode);
    return true;
}

int umon_process_filter(const umon_proc_list *list, const char *query,
                        int *out_indices, int max_indices)
{
    int matched = 0;
    if (list == NULL || out_indices == NULL || max_indices <= 0) {
        return 0;
    }
    for (int i = 0; i < list->count && matched < max_indices; i++) {
        char pid_buf[16];
        snprintf(pid_buf, sizeof(pid_buf), "%d", (int)list->items[i].pid);
        if (query == NULL || query[0] == '\0' ||
            str_contains_ci(list->items[i].name, query) ||
            str_contains_ci(list->items[i].user_name, query) ||
            str_contains_ci(pid_buf, query)) {
            out_indices[matched++] = i;
        }
    }
    return matched;
}

bool umon_process_can_terminate(const umon_proc_info *proc, int32_t caller_uid,
                                bool caller_is_admin, char *reason, int reason_cap)
{
    if (proc == NULL) {
        if (reason != NULL && reason_cap > 0) {
            snprintf(reason, (size_t)reason_cap, "No process selected");
        }
        return false;
    }
    if (proc->pid <= 1) {
        if (reason != NULL && reason_cap > 0) {
            snprintf(reason, (size_t)reason_cap, "Protected kernel/init process (PID %d)",
                     (int)proc->pid);
        }
        return false;
    }
    if (proc->is_kernel || proc->state_char == 'Z' || proc->state_char == 'I') {
        if (reason != NULL && reason_cap > 0) {
            snprintf(reason, (size_t)reason_cap, "Protected kernel process (PID %d)",
                     (int)proc->pid);
        }
        return false;
    }
    if (proc->pid == umon_backend_caller_pid()) {
        if (reason != NULL && reason_cap > 0) {
            snprintf(reason, (size_t)reason_cap, "Cannot terminate active desktop session (PID %d)",
                     (int)proc->pid);
        }
        return false;
    }
    if (!caller_is_admin && caller_uid != 0 && proc->uid != caller_uid) {
        if (reason != NULL && reason_cap > 0) {
            snprintf(reason, (size_t)reason_cap, "Permission denied (owned by UID %d)",
                     (int)proc->uid);
        }
        return false;
    }
    if (reason != NULL && reason_cap > 0) {
        snprintf(reason, (size_t)reason_cap, "Allowed");
    }
    return true;
}

bool umon_process_terminate(const umon_proc_info *proc, int32_t caller_uid,
                            bool caller_is_admin, char *status, int status_cap)
{
    char reason[80];
    if (!umon_process_can_terminate(proc, caller_uid, caller_is_admin, reason, sizeof(reason))) {
        if (status != NULL && status_cap > 0) {
            snprintf(status, (size_t)status_cap, "%s", reason);
        }
        return false;
    }
    if (umon_backend_kill_process(proc->pid, 15)) {
        if (status != NULL && status_cap > 0) {
            snprintf(status, (size_t)status_cap, "Sent SIGTERM to PID %d (%s)",
                     (int)proc->pid, proc->name);
        }
        return true;
    }
    if (status != NULL && status_cap > 0) {
        snprintf(status, (size_t)status_cap, "Failed to signal PID %d", (int)proc->pid);
    }
    return false;
}
