/* ReUnix stage 6: SVR4.2 libc gaps needed by Xfce 3.8.
 * setitimer/getitimer/getdtablesize and glob/globfree. */
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <glob.h>
#include <stdio.h>

int getdtablesize(void)
{
    long v = sysconf(_SC_OPEN_MAX);
    return v > 0 ? (int)v : 64;
}

static struct itimerval s6_cur;

int setitimer(int which, struct itimerval *nv, struct itimerval *ov)
{
    unsigned sec;
    if (which != ITIMER_REAL) { errno = EINVAL; return -1; }
    if (ov) *ov = s6_cur;
    if (nv) {
        s6_cur = *nv;
        sec = (unsigned)nv->it_value.tv_sec + ((unsigned)nv->it_value.tv_usec + 999999u) / 1000000u;
        alarm(sec);
    }
    return 0;
}

int getitimer(int which, struct itimerval *v)
{
    if (which != ITIMER_REAL) { errno = EINVAL; return -1; }
    if (v) *v = s6_cur;
    return 0;
}

extern int fnmatch(const char *, const char *, int);

struct s6_glist { char **v; int n; int cap; };

static int s6_add(struct s6_glist *g, const char *s, int mark)
{
    struct stat st;
    char *copy;
    int d = (stat(s, &st) == 0 && S_ISDIR(st.st_mode));
    if (g->n >= g->cap) {
        int nc = g->cap ? g->cap * 2 : 16;
        char **nv = (char **)realloc(g->v, (nc + 1) * sizeof(char *));
        if (!nv) return -1;
        g->v = nv; g->cap = nc;
    }
    copy = (char *)malloc(strlen(s) + 2);
    if (!copy) return -1;
    strcpy(copy, s);
    if ((mark || (mark == 0 && 0)) && d) strcat(copy, "/");
    g->v[g->n++] = copy;
    g->v[g->n] = 0;
    return 0;
}

static int s6_has_meta(const char *s)
{
    while (*s) { if (*s == '*' || *s == '?' || *s == '[') return 1; s++; }
    return 0;
}

static int s6_glob_dir(const char *dir, const char *pat, struct s6_glist *g, int flags)
{
    DIR *dp;
    struct dirent *de;
    int found = 0;
    int showdot = (pat[0] == '.');
    dp = opendir(dir);
    if (!dp) return (flags & GLOB_ERR) ? GLOB_ABORTED : 0;
    while ((de = readdir(dp)) != 0) {
        char path[1024];
        if (!showdot && de->d_name[0] == '.') continue;
        if (fnmatch(pat, de->d_name, 0) != 0) continue;
        if (strlen(dir) + strlen(de->d_name) + 2 >= sizeof(path)) continue;
        if (dir[0] == '/' && dir[1] == 0) sprintf(path, "/%s", de->d_name);
        else sprintf(path, "%s/%s", dir, de->d_name);
        if (s6_add(g, path, (flags & GLOB_MARK) ? 1 : 0) != 0) { closedir(dp); return GLOB_NOSPACE; }
        found++;
    }
    closedir(dp);
    return found ? 0 : GLOB_NOMATCH;
}

static int s6_glob_walk(const char *prefix, const char *rest, struct s6_glist *g, int flags)
{
    char seg[1024];
    const char *slash = strchr(rest, '/');
    const char *base;
    char prefixbuf[1024];
    int rc = GLOB_NOMATCH;
    int seglen, plen;
    if (!slash) {
        base = (*rest) ? prefix : (prefix[0] ? prefix : ".");
        if (*rest) return s6_glob_dir(prefix[0] ? prefix : ".", rest, g, flags);
        return s6_glob_dir(base, "*", g, flags);
    }
    seglen = slash - rest;
    if (seglen >= (int)sizeof(seg)) return GLOB_NOMATCH;
    memcpy(seg, rest, seglen); seg[seglen] = 0;
    plen = strlen(prefix);
    if (prefix[0] && prefix[plen - 1] != '/') { strcpy(prefixbuf, prefix); strcat(prefixbuf, "/"); strcat(prefixbuf, seg); }
    else { strcpy(prefixbuf, prefix); strcat(prefixbuf, seg); }
    if (!s6_has_meta(seg)) {
        struct stat st;
        if (stat(prefixbuf, &st) != 0) return GLOB_NOMATCH;
        return s6_glob_walk(prefixbuf, slash + 1, g, flags);
    }
    {
        DIR *dp = opendir(prefix[0] ? prefix : ".");
        struct dirent *de;
        if (!dp) return (flags & GLOB_ERR) ? GLOB_ABORTED : GLOB_NOMATCH;
        while ((de = readdir(dp)) != 0) {
            char child[1024];
            if (de->d_name[0] == '.' && seg[0] != '.') continue;
            if (fnmatch(seg, de->d_name, 0) != 0) continue;
            if (prefix[0]) sprintf(child, "%s%s", prefix[plen - 1] == '/' ? prefix : prefixbuf, prefix[plen - 1] == '/' ? de->d_name : "");
            else sprintf(child, "%s", de->d_name);
            {
                char base[1024];
                int l = strlen(prefix);
                if (prefix[0]) {
                    if (prefix[l-1] == '/') sprintf(base, "%s%s", prefix, de->d_name);
                    else sprintf(base, "%s/%s", prefix, de->d_name);
                } else sprintf(base, "%s", de->d_name);
                rc = s6_glob_walk(base, slash + 1, g, flags);
            }
            (void)child;
        }
        closedir(dp);
    }
    return (g->n ? 0 : rc);
}

int glob(const char *pattern, int flags, int (*errfunc)(const char *, int), glob_t *pglob)
{
    struct s6_glist g;
    int rc;
    int i;
    if (!pattern || !pglob) return GLOB_BADPAT;
    if (!(flags & GLOB_APPEND)) { pglob->gl_pathv = 0; pglob->gl_pathc = 0; }
    g.v = 0; g.n = 0; g.cap = 0;
    if (s6_has_meta(pattern)) {
        if (pattern[0] == '/') rc = s6_glob_walk("/", pattern + 1, &g, flags);
        else rc = s6_glob_walk("", pattern, &g, flags);
    } else {
        struct stat st;
        if (stat(pattern, &st) == 0) rc = s6_add(&g, pattern, (flags & GLOB_MARK) ? 1 : 0);
        else rc = GLOB_NOMATCH;
    }
    if (rc == GLOB_NOMATCH && (flags & GLOB_NOCHECK)) { rc = s6_add(&g, pattern, 0); g.n ? (rc = 0) : 0; }
    if (g.n == 0 && rc == GLOB_NOMATCH) { free(g.v); if (!(flags & GLOB_NOCHECK)) return GLOB_NOMATCH; }
    if (!(flags & GLOB_NOSORT) && g.n > 1) {
        for (i = 0; i < g.n; i++) { int j; for (j = i + 1; j < g.n; j++) if (strcmp(g.v[i], g.v[j]) > 0) { char *t = g.v[i]; g.v[i] = g.v[j]; g.v[j] = t; } }
    }
    if (flags & GLOB_DOOFFS) {
        int offs = (int)pglob->gl_offs;
        char **nv = (char **)malloc((offs + g.n + 1) * sizeof(char *));
        if (!nv) { for (i = 0; i < g.n; i++) free(g.v[i]); free(g.v); return GLOB_NOSPACE; }
        for (i = 0; i < offs; i++) nv[i] = 0;
        for (i = 0; i < g.n; i++) nv[offs + i] = g.v[i];
        nv[offs + g.n] = 0;
        free(g.v);
        pglob->gl_pathv = nv;
    } else {
        pglob->gl_pathv = g.v;
    }
    pglob->gl_pathc = g.n;
    pglob->gl_str = 0;
    return (g.n || (flags & GLOB_NOCHECK)) ? 0 : rc;
}

void globfree(glob_t *pglob)
{
    int i;
    if (!pglob || !pglob->gl_pathv) return;
    for (i = 0; i < (int)pglob->gl_pathc; i++) free(pglob->gl_pathv[i]);
    free(pglob->gl_pathv);
    pglob->gl_pathv = 0;
    pglob->gl_pathc = 0;
}

/* SVR4.2 exposes _environ; Xfce/xftree expects environ. */
extern char **_environ;
char **environ = 0;

static void s6_init_environ(void) __attribute__((constructor));
static void s6_init_environ(void)
{
    if (_environ) environ = _environ;
}
