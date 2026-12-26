/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/usvc - ReUnix service supervisor.
 *
 * Service definitions live in /etc/usvc.conf, one line per service:
 *   service <name> type=<daemon|oneshot> restart=<never|on-failure|always>
 *           max=<N> delay=<ms> after=<dep1,dep2> cmd=<command line>
 *
 * Commands:
 *   usvc start <name>             start dependencies first, then the service
 *   usvc stop <name>              SIGTERM the service and mark it stopped
 *   usvc restart <name>
 *   usvc status [<name>]          print service state
 *   usvc list                     list configured services and state
 *   usvc plan [<name>]            print resolved startup order
 *   usvc supervise <name>|--all [--cycles N] [--interval MS]
 *                                 restart-failure supervision loop
 *   usvc boot                     recovery check, ordered startup, supervisor
 *   usvc shutdown [--no-power]    stop services in reverse order, sync, poweroff
 *   usvc run <service> <path>     legacy one-shot foreground runner
 *
 * Runtime state is kept in /var/run/usvc/<name>.pid and
 * /var/run/usvc/<name>.state.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"
#include "reunix/w5_services.h"

#define MAX_SVC 16
#define MAX_DEPS 4
#define STATE_DIR "/var/run/usvc"
#define CONF_FILE "/etc/usvc.conf"

#define TYPE_DAEMON 0
#define TYPE_ONESHOT 1
#define RESTART_NEVER 0
#define RESTART_ONFAIL 1
#define RESTART_ALWAYS 2

struct svc {
    int used;
    char name[16];
    char cmd[160];
    char deps[MAX_DEPS][16];
    int ndeps;
    int type;
    int restart;
    int max_restarts;
    int delay_ms;
};

static struct svc svcs[MAX_SVC];
static int nsvc = 0;

/* ---- small helpers ---- */

static void str_copy(char *dst, const char *src, int max)
{
    int i = 0;

    while (src[i] && i + 1 < max) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static int read_text(const char *path, char *buf, int cap)
{
    int fd = v7_open(path, V7_O_RDONLY);
    int n;

    if (fd < 0)
        return -1;
    n = v7_read(fd, buf, cap - 1);
    v7_close(fd);
    if (n < 0)
        n = 0;
    buf[n] = '\0';
    return n;
}

static void ensure_dir(const char *path)
{
    struct v7_stat st;

    if (v7_stat(path, &st) < 0)
        v7_mknod(path, 040755, 0);
}

static void ensure_log_dir(void)
{
    ensure_dir("/var");
    ensure_dir("/var/log");
}

static void ensure_state_dirs(void)
{
    ensure_dir("/var");
    ensure_dir("/var/run");
    ensure_dir(STATE_DIR);
}

static int find_svc(const char *name)
{
    for (int i = 0; i < nsvc; i++) {
        if (strcmp(svcs[i].name, name) == 0)
            return i;
    }
    return -1;
}

/* ---- configuration ---- */

static void parse_deps(struct svc *s, const char *v)
{
    s->ndeps = 0;
    while (*v && s->ndeps < MAX_DEPS) {
        int i = 0;

        while (*v && *v != ',' && i < 15) {
            s->deps[s->ndeps][i] = *v;
            v++;
            i++;
        }
        s->deps[s->ndeps][i] = '\0';
        if (i > 0)
            s->ndeps++;
        if (*v == ',')
            v++;
    }
}

static void apply_field(struct svc *s, const char *kv, const char *val)
{
    if (strcmp(kv, "type") == 0) {
        if (strcmp(val, "oneshot") == 0)
            s->type = TYPE_ONESHOT;
        else
            s->type = TYPE_DAEMON;
    } else if (strcmp(kv, "restart") == 0) {
        if (strcmp(val, "always") == 0)
            s->restart = RESTART_ALWAYS;
        else if (strcmp(val, "on-failure") == 0)
            s->restart = RESTART_ONFAIL;
        else
            s->restart = RESTART_NEVER;
    } else if (strcmp(kv, "max") == 0) {
        s->max_restarts = atoi(val);
    } else if (strcmp(kv, "delay") == 0) {
        s->delay_ms = atoi(val);
    } else if (strcmp(kv, "after") == 0) {
        parse_deps(s, val);
    }
}

static void parse_field_token(struct svc *s, const char *kv)
{
    const char *val = strchr(kv, '=');
    char key[32];
    int i = 0;

    if (val == NULL)
        return;
    while (*kv && *kv != '=' && i + 1 < 32) {
        key[i] = *kv;
        kv++;
        i++;
    }
    key[i] = '\0';
    apply_field(s, key, val + 1);
}

static char *trim_spaces(char *p)
{
    while (*p == ' ' || *p == '\t')
        p++;
    return p;
}

static int parse_service_line(char *line, struct svc *s)
{
    char *tok;
    char *cmdpos;
    int i = 0;

    memset(s, 0, sizeof(*s));
    s->used = 1;
    s->type = TYPE_DAEMON;
    s->restart = RESTART_NEVER;
    s->delay_ms = 200;
    cmdpos = strstr(line, "cmd=");
    if (cmdpos != NULL) {
        str_copy(s->cmd, cmdpos + 4, (int)sizeof(s->cmd));
        *cmdpos = '\0';
    }
    tok = trim_spaces(line);
    if (strncmp(tok, "service", 7) != 0 || (tok[7] != ' ' && tok[7] != '\t'))
        return 0;
    tok = trim_spaces(tok + 8);
    while (*tok && *tok != ' ' && *tok != '\t' && i < 15) {
        s->name[i] = *tok;
        tok++;
        i++;
    }
    s->name[i] = '\0';
    while (*tok) {
        const char *kv = tok;

        while (*tok && *tok != ' ' && *tok != '\t')
            tok++;
        if (*tok)
            *tok++ = '\0';
        tok = trim_spaces(tok);
        parse_field_token(s, kv);
    }
    return s->name[0] != '\0';
}

static void load_config(void)
{
    char buf[4096];
    char *p;
    int n;

    nsvc = 0;
    n = read_text(CONF_FILE, buf, (int)sizeof(buf));
    if (n <= 0)
        return;
    p = buf;
    while (*p && nsvc < MAX_SVC) {
        char *eol = p;
        char *next;

        while (*eol && *eol != '\n')
            eol++;
        next = *eol ? eol + 1 : eol;
        *eol = '\0';
        p = trim_spaces(p);
        if (*p != '\0' && *p != '#' && parse_service_line(p, &svcs[nsvc]))
            nsvc++;
        p = next;
    }
}

/* ---- state files ---- */

static void state_path(char *dst, int cap, const char *name, const char *suffix)
{
    snprintf(dst, (size_t)cap, "%s/%s.%s", STATE_DIR, name, suffix);
}

static void write_state(const char *name, const char *state, int value, int restarts)
{
    char path[64];
    char buf[64];
    int n;
    int fd;

    ensure_state_dirs();
    state_path(path, (int)sizeof(path), name, "state");
    n = snprintf(buf, sizeof(buf), "%s %d %d\n", state, value, restarts);
    fd = v7_creat(path, 0644);
    if (fd >= 0) {
        v7_write(fd, buf, n);
        v7_close(fd);
    }
}

static void parse_state_buf(const char *buf, char *state, int cap, int *value, int *restarts)
{
    const char *p = buf;
    int i = 0;

    while (*p && *p != ' ' && i + 1 < cap) {
        state[i] = *p;
        p++;
        i++;
    }
    state[i] = '\0';
    while (*p == ' ')
        p++;
    *value = atoi(p);
    while (*p && *p != ' ' && *p != '\n')
        p++;
    while (*p == ' ')
        p++;
    *restarts = atoi(p);
}

static int read_state(const char *name, char *state, int cap, int *value, int *restarts)
{
    char path[64];
    char buf[96];
    int n;

    state_path(path, (int)sizeof(path), name, "state");
    n = read_text(path, buf, (int)sizeof(buf));
    if (n <= 0) {
        str_copy(state, "none", cap);
        *value = 0;
        *restarts = 0;
        return -1;
    }
    parse_state_buf(buf, state, cap, value, restarts);
    return 0;
}

static int read_pid_file(const char *path)
{
    char buf[24];
    int n = read_text(path, buf, (int)sizeof(buf));

    if (n <= 0)
        return -1;
    return atoi(buf);
}

/* ---- process spawning ---- */

static int split_command(const char *cmd, char *argbuf, int cap, char *argv[], int max_args)
{
    int argc = 0;
    char *p;

    str_copy(argbuf, cmd, cap);
    p = argbuf;
    while (*p && argc + 1 < max_args) {
        p = trim_spaces(p);
        if (*p == '\0')
            break;
        argv[argc] = p;
        argc++;
        while (*p && *p != ' ' && *p != '\t')
            p++;
        if (*p)
            *p++ = '\0';
    }
    argv[argc] = NULL;
    return argc;
}

static void child_redirect(const struct svc *s)
{
    char logpath[64];
    int in;
    int out;

    ensure_log_dir();
    in = v7_open("/dev/null", V7_O_RDONLY);
    if (in >= 0) {
        v7_dup2(in, 0);
        if (in != 0)
            v7_close(in);
    }
    snprintf(logpath, sizeof(logpath), "/var/log/%s.log", s->name);
    out = v7_open(logpath, V7_O_WRONLY);
    if (out < 0)
        out = v7_creat(logpath, 0644);
    if (out >= 0) {
        v7_lseek(out, 0, 2);
        v7_dup2(out, 1);
        v7_dup2(out, 2);
        if (out > 2)
            v7_close(out);
    }
}

static int exec_service(char *argv[])
{
    char *envp[3];

    envp[0] = "PATH=/usr/bin:/bin";
    envp[1] = "HOME=/";
    envp[2] = NULL;
    v7_execve(argv[0], argv, envp);
    return 127;
}

static int spawn_service(const struct svc *s)
{
    char argbuf[160];
    char *argv[12];
    int argc;
    int pid;

    argc = split_command(s->cmd, argbuf, (int)sizeof(argbuf), argv, 12);
    if (argc == 0)
        return -1;
    pid = v7_fork();
    if (pid != 0)
        return pid;
    v7_setsid();
    child_redirect(s);
    v7_exit(exec_service(argv));
    return -1;
}

static void append_log(const char *line)
{
    int fd;

    ensure_log_dir();
    fd = v7_open("/var/log/usvc.log", V7_O_WRONLY);
    if (fd < 0)
        fd = v7_creat("/var/log/usvc.log", 0644);
    if (fd >= 0) {
        v7_lseek(fd, 0, 2);
        v7_write(fd, line, (int)strlen(line));
        v7_write(fd, "\n", 1);
        v7_close(fd);
    }
}

static void log_event3(const char *event, const char *name, int value)
{
    char msg[160];

    snprintf(msg, sizeof(msg), "%d %s %s %d", (int)v7_time(0), event, name, value);
    append_log(msg);
}

/* ---- dependency plan ---- */

static void plan_visit(int idx, int *order, int *n, int *visit)
{
    if (visit[idx] != 0)
        return;
    visit[idx] = 1;
    for (int i = 0; i < svcs[idx].ndeps; i++) {
        int j = find_svc(svcs[idx].deps[i]);
        if (j >= 0 && visit[j] == 0)
            plan_visit(j, order, n, visit);
    }
    visit[idx] = 2;
    order[(*n)++] = idx;
}

static int build_plan(const char *target, int *order)
{
    int n = 0;
    int visit[MAX_SVC];

    for (int i = 0; i < MAX_SVC; i++)
        visit[i] = 0;
    if (target != NULL && target[0] != '\0') {
        int idx = find_svc(target);
        if (idx < 0)
            return -1;
        plan_visit(idx, order, &n, visit);
    } else {
        for (int i = 0; i < nsvc; i++)
            plan_visit(i, order, &n, visit);
    }
    return n;
}

static int deps_ok(const struct svc *s)
{
    for (int i = 0; i < s->ndeps; i++) {
        char state[16];
        int value = 0;
        int restarts = 0;

        if (find_svc(s->deps[i]) < 0)
            continue;
        read_state(s->deps[i], state, (int)sizeof(state), &value, &restarts);
        if (strcmp(state, "running") == 0 && v7_kill(value, 0) == 0)
            continue;
        if (strcmp(state, "oneshot") == 0 && value == 0)
            continue;
        return 0;
    }
    return 1;
}

/* ---- start/stop ---- */

static int start_oneshot(const struct svc *s, int restarts)
{
    int st = 0;
    int status;

    if (v7_wait(&st) < 0)
        st = 127 << 8;
    status = (st >> 8) & 0xff;
    if (status == 0) {
        write_state(s->name, "oneshot", 0, restarts);
        printf("USVC_ONESTOP_OK %s status=0\n", s->name);
        log_event3("oneshot-ok", s->name, 0);
        return 0;
    }
    write_state(s->name, "failed", status, restarts);
    printf("USVC_ONESTOP_FAIL %s status=%d\n", s->name, status);
    log_event3("oneshot-fail", s->name, status);
    return 1;
}

static int start_daemon(const struct svc *s, int pid, int restarts)
{
    int st = 0;
    int status = 127;

    v7_poll(0, 0, 150);
    if (v7_kill(pid, 0) == 0) {
        write_state(s->name, "running", pid, restarts);
        printf("USVC_STARTED %s pid=%d\n", s->name, pid);
        log_event3("started", s->name, pid);
        return 0;
    }
    if (v7_wait(&st) >= 0)
        status = (st >> 8) & 0xff;
    write_state(s->name, "failed", status, restarts);
    printf("USVC_START_FAIL %s status=%d\n", s->name, status);
    log_event3("start-fail", s->name, status);
    return 1;
}

static int start_one(const struct svc *s)
{
    char state[16];
    int value = 0;
    int restarts = 0;
    int pid;

    read_state(s->name, state, (int)sizeof(state), &value, &restarts);
    if (strcmp(state, "running") == 0 && v7_kill(value, 0) == 0) {
        printf("USVC_ALREADY_RUNNING %s pid=%d\n", s->name, value);
        return 0;
    }
    if (strcmp(state, "oneshot") == 0 && value == 0) {
        printf("USVC_ALREADY_RUNNING %s oneshot=ok\n", s->name);
        return 0;
    }
    if (!deps_ok(s)) {
        printf("USVC_DEP_FAILED %s\n", s->name);
        write_state(s->name, "failed", -1, restarts);
        return 1;
    }
    pid = spawn_service(s);
    if (pid < 0) {
        printf("USVC_START_FAIL %s fork_errno=%d\n", s->name, v7_errno);
        write_state(s->name, "failed", 127, restarts);
        return 1;
    }
    if (s->type == TYPE_ONESHOT)
        return start_oneshot(s, restarts);
    return start_daemon(s, pid, restarts);
}

static int cmd_start(const char *name)
{
    int order[MAX_SVC];
    int n = build_plan(name, order);
    int target;

    if (n < 0) {
        printf("USVC_UNKNOWN %s\n", name);
        return 1;
    }
    target = find_svc(name);
    for (int i = 0; i < n; i++) {
        int rc = start_one(&svcs[order[i]]);

        if (rc == 0)
            continue;
        if (order[i] == target)
            return 1;
        printf("USVC_DEP_FAILED %s\n", name);
        printf("USVC_START_ABORT %s after %s\n", name, svcs[order[i]].name);
        return 1;
    }
    return 0;
}

static int stop_one(struct svc *s, int quiet)
{
    char state[16];
    int value = 0;
    int restarts = 0;

    read_state(s->name, state, (int)sizeof(state), &value, &restarts);
    if (strcmp(state, "running") != 0 || value <= 0) {
        write_state(s->name, "stopped", 0, restarts);
        if (!quiet)
            printf("USVC_STOPPED %s\n", s->name);
        return 0;
    }
    v7_kill(value, 15);
    for (int i = 0; i < 20; i++) {
        if (v7_kill(value, 0) != 0)
            break;
        v7_poll(0, 0, 25);
    }
    if (v7_kill(value, 0) == 0)
        v7_kill(value, 9);
    write_state(s->name, "stopped", 0, restarts);
    if (!quiet)
        printf("USVC_STOPPED %s pid=%d\n", s->name, value);
    log_event3("stopped", s->name, value);
    return 0;
}

/* ---- supervision ---- */

static int restart_allowed(const struct svc *s, int status, int restarts)
{
    if (s->restart == RESTART_NEVER)
        return 0;
    if (s->restart == RESTART_ONFAIL && status == 0)
        return 0;
    if (s->max_restarts > 0 && restarts >= s->max_restarts)
        return 0;
    return 1;
}

static void respawn_service(struct svc *s, int restarts)
{
    int newpid;

    if (s->delay_ms > 0)
        v7_poll(0, 0, s->delay_ms);
    newpid = spawn_service(s);
    printf("USVC_RESTART %s attempt=%d pid=%d\n", s->name, restarts, newpid);
    if (newpid > 0) {
        v7_poll(0, 0, 100);
        write_state(s->name, "running", newpid, restarts);
    } else {
        write_state(s->name, "failed", 127, restarts);
    }
}

static void supervise_one(struct svc *s)
{
    char state[16];
    int pid = 0;
    int restarts = 0;
    int st = 0;
    int status;

    read_state(s->name, state, (int)sizeof(state), &pid, &restarts);
    if (strcmp(state, "running") != 0)
        return;
    if (pid > 0 && v7_kill(pid, 0) == 0)
        return;
    if (v7_wait(&st) < 0)
        st = 1 << 8; /* orphaned child: exit status unknown, treat as failure */
    status = (st >> 8) & 0xff;
    if (!restart_allowed(s, status, restarts)) {
        write_state(s->name, status == 0 ? "stopped" : "failed", status, restarts);
        printf("USVC_GAVE_UP %s restarts=%d last_status=%d\n", s->name, restarts, status);
        log_event3("gave-up", s->name, restarts);
        return;
    }
    restarts++;
    log_event3("restart", s->name, restarts);
    respawn_service(s, restarts);
}

static int collect_targets(const char *name, int *targets)
{
    if (name != NULL) {
        int idx = find_svc(name);

        if (idx < 0) {
            printf("USVC_UNKNOWN %s\n", name);
            return -1;
        }
        targets[0] = idx;
        return 1;
    }
    {
        int order[MAX_SVC];
        int n = build_plan(NULL, order);
        int count = 0;

        for (int i = 0; i < n; i++) {
            if (svcs[order[i]].type == TYPE_DAEMON &&
                svcs[order[i]].restart != RESTART_NEVER)
                targets[count++] = order[i];
        }
        return count;
    }
}

static int cmd_supervise(const char *name, int cycles, int interval_ms)
{
    int targets[MAX_SVC];
    int ntargets = collect_targets(name, targets);
    int cycle = 0;

    if (ntargets < 0)
        return 1;
    printf("USVC_SUPERVISOR_START targets=%d\n", ntargets);
    while (cycles < 0 || cycle < cycles) {
        for (int i = 0; i < ntargets; i++)
            supervise_one(&svcs[targets[i]]);
        cycle++;
        if (cycles < 0 || cycle < cycles)
            v7_poll(0, 0, interval_ms);
    }
    printf("USVC_SUPERVISOR_DONE cycles=%d\n", cycle);
    return 0;
}

/* ---- status/list/plan ---- */

static const char *type_name(int t)
{
    if (t == TYPE_ONESHOT)
        return "oneshot";
    return "daemon";
}

static const char *restart_name(int r)
{
    if (r == RESTART_ALWAYS)
        return "always";
    if (r == RESTART_ONFAIL)
        return "on-failure";
    return "never";
}

static void print_service(const struct svc *s)
{
    char state[16];
    int value = 0;
    int restarts = 0;

    read_state(s->name, state, (int)sizeof(state), &value, &restarts);
    printf("USVC_SERVICE %s state=%s value=%d restarts=%d type=%s restart=%s\n",
           s->name, state, value, restarts, type_name(s->type), restart_name(s->restart));
}

static int status_legacy(const char *name)
{
    char path[64];
    int pid;

    snprintf(path, sizeof(path), "/var/run/usvc.%s.pid", name);
    pid = read_pid_file(path);
    if (pid < 0) {
        printf("USVC_STOPPED %s\n", name);
        return 1;
    }
    if (v7_kill(pid, 0) == 0) {
        printf("USVC_RUNNING %s\n", name);
        return 0;
    }
    printf("USVC_DEAD %s\n", name);
    return 1;
}

static int status_one(const char *name)
{
    char state[16];
    int value = 0;
    int restarts = 0;

    read_state(name, state, (int)sizeof(state), &value, &restarts);
    if (strcmp(state, "running") == 0) {
        if (v7_kill(value, 0) == 0) {
            printf("USVC_RUNNING %s pid=%d restarts=%d\n", name, value, restarts);
            return 0;
        }
        printf("USVC_DEAD %s pid=%d restarts=%d\n", name, value, restarts);
        return 1;
    }
    if (strcmp(state, "oneshot") == 0) {
        printf("USVC_EXITED %s status=%d\n", name, value);
        return value == 0 ? 0 : 1;
    }
    if (strcmp(state, "failed") == 0) {
        printf("USVC_FAILED %s status=%d restarts=%d\n", name, value, restarts);
        return 1;
    }
    printf("USVC_STOPPED %s\n", name);
    return strcmp(state, "stopped") == 0 ? 0 : 1;
}

static int cmd_status(const char *name)
{
    if (name != NULL && find_svc(name) < 0)
        return status_legacy(name);
    if (name != NULL)
        return status_one(name);
    for (int i = 0; i < nsvc; i++)
        print_service(&svcs[i]);
    return 0;
}

static int cmd_plan(const char *name)
{
    int order[MAX_SVC];
    int n = build_plan(name, order);

    if (n < 0) {
        printf("USVC_UNKNOWN %s\n", name);
        return 1;
    }
    printf("USVC_PLAN");
    for (int i = 0; i < n; i++)
        printf(" %s", svcs[order[i]].name);
    printf("\n");
    return 0;
}

/* ---- boot/shutdown/recovery ---- */

static void recovery_check(void)
{
    struct v7_stat st;
    int stale = 0;

    if (v7_stat("/etc/.unclean", &st) != 0) {
        printf("USVC_RECOVERY_CLEAN\n");
        return;
    }
    printf("USVC_RECOVERY_START unclean_marker=present\n");
    for (int i = 0; i < nsvc; i++) {
        char state[16];
        int pid = 0;
        int restarts = 0;

        if (read_state(svcs[i].name, state, (int)sizeof(state), &pid, &restarts) == 0 &&
            strcmp(state, "running") == 0 && pid > 0 && v7_kill(pid, 0) != 0) {
            write_state(svcs[i].name, "failed", -1, restarts);
            stale++;
        }
    }
    append_log("boot: crash recovery from unclean shutdown");
    printf("USVC_RECOVERY_DONE stale=%d\n", stale);
}

static void write_unclean_marker(void)
{
    int fd = v7_creat("/etc/.unclean", 0644);

    if (fd >= 0) {
        v7_write(fd, "1\n", 2);
        v7_close(fd);
    }
}

static void supervisor_child(void)
{
    char *argv[6];
    int out;

    ensure_log_dir();
    out = v7_open("/var/log/usvc-supervisor.log", V7_O_WRONLY);
    if (out < 0)
        out = v7_creat("/var/log/usvc-supervisor.log", 0644);
    if (out >= 0) {
        v7_lseek(out, 0, 2);
        v7_dup2(out, 1);
        v7_dup2(out, 2);
    }
    argv[0] = "/usr/bin/usvc";
    argv[1] = "supervise";
    argv[2] = "--all";
    argv[3] = "--cycles";
    argv[4] = "-1";
    argv[5] = NULL;
    v7_exit(exec_service(argv));
}

static void launch_supervisor(void)
{
    int pid = v7_fork();

    if (pid == 0)
        supervisor_child();
    if (pid > 0) {
        char path[64];
        char buf[16];
        int fd;
        int l;

        ensure_state_dirs();
        snprintf(path, sizeof(path), "%s/supervisor.pid", STATE_DIR);
        fd = v7_creat(path, 0644);
        if (fd >= 0) {
            l = snprintf(buf, sizeof(buf), "%d\n", pid);
            v7_write(fd, buf, l);
            v7_close(fd);
        }
        printf("USVC_SUPERVISOR pid=%d\n", pid);
    }
}

static int cmd_boot(void)
{
    int order[MAX_SVC];
    int n;
    int started = 0;
    int failed = 0;
    int skipped = 0;

    ensure_log_dir();
    ensure_state_dirs();
    recovery_check();
    write_unclean_marker();
    n = build_plan(NULL, order);
    for (int i = 0; i < n; i++) {
        int rc;

        if (!deps_ok(&svcs[order[i]])) {
            printf("USVC_SKIP %s missing_dependency\n", svcs[order[i]].name);
            skipped++;
            failed++;
            continue;
        }
        rc = start_one(&svcs[order[i]]);
        if (rc == 0)
            started++;
        else
            failed++;
    }
    printf("USVC_BOOT started=%d failed=%d skipped=%d\n", started, failed, skipped);
    log_event3("boot-started", "", started);
    launch_supervisor();
    return failed ? 1 : 0;
}

static int cmd_shutdown(int power)
{
    int order[MAX_SVC];
    int n = build_plan(NULL, order);
    int sup;

    ensure_state_dirs();
    sup = read_pid_file(STATE_DIR "/supervisor.pid");
    if (sup > 0) {
        v7_kill(sup, 15);
        v7_poll(0, 0, 50);
    }
    for (int i = n - 1; i >= 0; i--) {
        if (svcs[order[i]].type == TYPE_DAEMON)
            stop_one(&svcs[order[i]], 0);
    }
    v7_sync();
    v7_unlink("/etc/.unclean");
    v7_unlink(STATE_DIR "/supervisor.pid");
    printf("USVC_SHUTDOWN_CLEAN\n");
    append_log("shutdown: clean");
    if (power) {
        struct w5_req req;

        memset(&req, 0, sizeof(req));
        req.op = W5_OP_POWER;
        req.a0 = W5_POWER_OFF;
        printf("REUNIX_POWEROFF_REQUESTED\n");
        v7_w5sys(&req);
    }
    return 0;
}

/* ---- legacy run ---- */

static int cmd_run(int argc, char **argv)
{
    char pid_path[64];
    char pbuf[16];
    int pid;
    int st = 0;
    int fd;
    int plen;

    if (argc < 4) {
        printf("usage: usvc run <service> <exec_path>\n");
        return 1;
    }
    ensure_state_dirs();
    snprintf(pid_path, sizeof(pid_path), "/var/run/usvc.%s.pid", argv[2]);
    pid = v7_fork();
    if (pid < 0)
        return 1;
    if (pid == 0) {
        char *cargv[2];
        char *cenvp[2];

        cargv[0] = argv[3];
        cargv[1] = NULL;
        cenvp[0] = "PATH=/usr/bin:/bin";
        cenvp[1] = NULL;
        v7_execve(argv[3], cargv, cenvp);
        v7_exit(127);
    }
    plen = snprintf(pbuf, sizeof(pbuf), "%d\n", pid);
    fd = v7_creat(pid_path, 0644);
    if (fd >= 0) {
        v7_write(fd, pbuf, plen);
        v7_close(fd);
    }
    printf("USVC_STARTED %s\n", argv[2]);
    if (v7_wait(&st) < 0)
        return 1;
    v7_unlink(pid_path);
    printf("USVC_EXITED %s\n", argv[2]);
    return (st == 0) ? 0 : 1;
}

static int cmd_stop(const char *name)
{
    int idx = find_svc(name);

    if (idx >= 0)
        return stop_one(&svcs[idx], 0);
    {
        char path[64];
        int pid;

        snprintf(path, sizeof(path), "/var/run/usvc.%s.pid", name);
        pid = read_pid_file(path);
        if (pid > 0)
            v7_kill(pid, 15);
        v7_unlink(path);
        printf("USVC_STOPPED %s\n", name);
    }
    return 0;
}

static int cmd_list(void)
{
    for (int i = 0; i < nsvc; i++)
        print_service(&svcs[i]);
    return 0;
}

static int cmd_supervise_args(int argc, char **argv)
{
    const char *target = NULL;
    int cycles = -1;
    int interval = 200;

    {
        int i = 2;
        while (i < argc) {
            if (strcmp(argv[i], "--all") == 0) {
                target = NULL;
                i++;
            } else if (strcmp(argv[i], "--cycles") == 0 && i + 1 < argc) {
                cycles = atoi(argv[i + 1]);
                i += 2;
            } else if (strcmp(argv[i], "--interval") == 0 && i + 1 < argc) {
                interval = atoi(argv[i + 1]);
                i += 2;
            } else {
                target = argv[i];
                i++;
            }
        }
    }
    return cmd_supervise(target, cycles, interval);
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        printf("usage: usvc <start|stop|restart|status|list|plan|supervise|boot|shutdown|run> ...\n");
        return 1;
    }
    if (strcmp(argv[1], "run") == 0)
        return cmd_run(argc, argv);
    load_config();
    if (strcmp(argv[1], "start") == 0 && argc >= 3)
        return cmd_start(argv[2]);
    if (strcmp(argv[1], "restart") == 0 && argc >= 3) {
        int idx = find_svc(argv[2]);
        if (idx >= 0)
            stop_one(&svcs[idx], 0);
        return cmd_start(argv[2]);
    }
    if (strcmp(argv[1], "stop") == 0 && argc >= 3)
        return cmd_stop(argv[2]);
    if (strcmp(argv[1], "status") == 0)
        return cmd_status(argc >= 3 ? argv[2] : NULL);
    if (strcmp(argv[1], "list") == 0)
        return cmd_list();
    if (strcmp(argv[1], "plan") == 0)
        return cmd_plan(argc >= 3 ? argv[2] : NULL);
    if (strcmp(argv[1], "supervise") == 0)
        return cmd_supervise_args(argc, argv);
    if (strcmp(argv[1], "boot") == 0)
        return cmd_boot();
    if (strcmp(argv[1], "shutdown") == 0) {
        int power = !(argc >= 3 && strcmp(argv[2], "--no-power") == 0);
        return cmd_shutdown(power);
    }
    printf("usvc: unknown command %s\n", argv[1]);
    return 1;
}
