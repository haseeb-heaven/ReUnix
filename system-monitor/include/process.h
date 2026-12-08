/* ReUnix project code; not part of original Research Unix V7.
 * Process table model inspired by AT&T SVR4 ps(1). */

#ifndef UMON_PROCESS_H
#define UMON_PROCESS_H

#include <stdbool.h>
#include <stdint.h>

#define UMON_MAX_PROCS 32

typedef enum umon_proc_sort_mode {
    UMON_SORT_CPU = 0,
    UMON_SORT_MEM,
    UMON_SORT_PID
} umon_proc_sort_mode;

typedef struct umon_proc_info {
    int32_t pid;
    int32_t ppid;
    int32_t uid;
    int32_t gid;
    char state_char;
    uint16_t cpu_pct_tenths;
    uint32_t mem_kib;
    int16_t priority;
    bool threads_available;
    uint16_t threads;
    uint32_t start_time;
    bool is_kernel;
    bool cpu_ticks_available;
    uint32_t cpu_ticks;
    char user_name[16];
    char name[32];
} umon_proc_info;

typedef struct umon_proc_list {
    umon_proc_info items[UMON_MAX_PROCS];
    int count;
    umon_proc_sort_mode sort_mode;
    int32_t prev_pid[UMON_MAX_PROCS];
    uint32_t prev_ticks[UMON_MAX_PROCS];
    int prev_count;
} umon_proc_list;

void umon_process_init(umon_proc_list *list);
bool umon_process_update(umon_proc_list *list, uint32_t dt_ms);
uint16_t umon_cpu_tenths_from_ticks(uint32_t delta_ticks, uint32_t dt_ms);
void umon_process_sort(umon_proc_list *list, umon_proc_sort_mode mode);
int umon_process_filter(const umon_proc_list *list, const char *query,
                        int *out_indices, int max_indices);
bool umon_process_can_terminate(const umon_proc_info *proc, int32_t caller_uid,
                                bool caller_is_admin, char *reason, int reason_cap);
bool umon_process_terminate(const umon_proc_info *proc, int32_t caller_uid,
                            bool caller_is_admin, char *status, int status_cap);

/* Backend hooks implemented in backends/process_backend.c */
bool umon_backend_read_processes(umon_proc_info *out_items, int max_items, int *out_count);
bool umon_backend_kill_process(int32_t pid, int sig);
int32_t umon_backend_caller_pid(void);

#endif
