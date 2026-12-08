/* ReUnix project code; not part of original Research Unix V7. */

#include "monitor.h"

#include <stdio.h>
#include <string.h>

void umon_system_info_update(umon_sys_info *info);

void umonitor_init(umon_context *ctx, const char *active_user)
{
    if (ctx == NULL) {
        return;
    }
    memset(ctx, 0, sizeof(*ctx));
    umon_sampler_init(&ctx->sampler, 1000U);
    umon_cpu_init(&ctx->cpu);
    umon_memory_init(&ctx->memory);
    umon_process_init(&ctx->processes);
    umon_storage_init(&ctx->storage);
    umon_network_init(&ctx->network);
    umon_system_info_update(&ctx->sys_info);

    ctx->active_tab = UMON_TAB_OVERVIEW;
    ctx->selected_proc_index = -1;
    ctx->selected_proc_pid = -1;
    ctx->caller_uid = umon_backend_caller_uid();
    snprintf(ctx->active_user, sizeof(ctx->active_user), "%s",
             (active_user != NULL && active_user[0] != '\0') ? active_user : "root");
    ctx->caller_is_admin = (strcmp(ctx->active_user, "root") == 0 || ctx->caller_uid == 0);
}

bool umonitor_sample(umon_context *ctx, uint64_t now_ms, bool force)
{
    uint32_t dt_ms;
    if (ctx == NULL) {
        return false;
    }
    if (!force && !umon_sampler_due(&ctx->sampler, now_ms)) {
        return false;
    }
    dt_ms = (ctx->sampler.sample_count > 0U && now_ms > ctx->sampler.last_sample_ms)
                ? (uint32_t)(now_ms - ctx->sampler.last_sample_ms)
                : ctx->sampler.interval_ms;

    umon_cpu_update(&ctx->cpu, dt_ms);
    umon_memory_update(&ctx->memory);
    umon_process_update(&ctx->processes, dt_ms);
    if (ctx->selected_proc_pid >= 0) {
        bool found = false;
        for (int i = 0; i < ctx->processes.count; i++) {
            if (ctx->processes.items[i].pid == ctx->selected_proc_pid) {
                found = true;
                break;
            }
        }
        if (!found) {
            ctx->selected_proc_index = -1;
            ctx->selected_proc_pid = -1;
        }
    }
    umon_storage_update(&ctx->storage, dt_ms);
    umon_network_update(&ctx->network, dt_ms);
    umon_system_info_update(&ctx->sys_info);
    umon_sampler_mark_sampled(&ctx->sampler, now_ms);
    return true;
}
