/*
 * ReUnix hybrid application provenance and child-process helpers.
 * Pure C11-compatible source (built with gcc 2.95.3 in the UnixWare 1.0 guest).
 * Not part of historical Unix sources.
 */
#ifndef REUNIX_PROV_H
#define REUNIX_PROV_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

#define REUNIX_PREFIX       "/work/reunix"
#define REUNIX_BIN_DIR      "/work/reunix/bin"
#define REUNIX_ED_PATH      "/usr/bin/ed"
#define REUNIX_SH_PATH      "/bin/sh"
#define REUNIX_LS_PATH      "/usr/bin/ls"
#define REUNIX_TAR_PATH     "/usr/sbin/tar"
#define REUNIX_COMPRESS     "/usr/bin/compress"
#define REUNIX_UNCOMPRESS   "/usr/bin/uncompress"
#define REUNIX_CP_PATH      "/usr/bin/cp"
#define REUNIX_MV_PATH      "/usr/bin/mv"
#define REUNIX_MKDIR_PATH   "/usr/bin/mkdir"
#define REUNIX_RM_PATH      "/usr/bin/rm"
#define REUNIX_VI_PATH      "/usr/bin/vi"
#define REUNIX_KVT_PATH     "/work/reunix/bin/kvt"

#define REUNIX_ED_TITLE \
    "[HYBRID] ReUnix Editor - Xlib C front-end + AT&T System V /usr/bin/ed"
#define REUNIX_FM_TITLE \
    "[HYBRID] ReUnix Files - Xlib C front-end + AT&T System V ls/cp/mv/tar/compress"
#define REUNIX_APPS_TITLE \
    "ReUnix Applications - ORIGINAL / MODERN / HYBRID provenance launcher"

#define REUNIX_ED_ABOUT \
"ReUnix Editor - HYBRID application\n\n" \
"Front-end: ReUnix C11 Xlib window (C, no C++).\n" \
"Original tool: AT&T UNIX System V /usr/bin/ed (Univel ed.sl 1.1 1.0, 10/31/92).\n\n" \
"The C window passes edit commands (line addressing, change, write, quit) to\n" \
"the real /usr/bin/ed binary through a pipe and saves the result with ed's w command.\n" \
"There is no reimplementation of the editor engine."

#define REUNIX_FM_ABOUT \
"ReUnix Files - HYBRID application\n\n" \
"Front-end: ReUnix C11 Xlib window (C, no C++).\n" \
"Original tools: AT&T UNIX System V /usr/bin/ls, /usr/bin/cp, /usr/bin/mv,\n" \
"/usr/bin/mkdir, /usr/bin/rm, /usr/sbin/tar, /usr/bin/compress, /usr/bin/uncompress.\n\n" \
"Every file operation is executed by the original AT&T Unix binaries; the\n" \
"C window only collects arguments, launches the tool and shows its output."

#define REUNIX_TERM_ABOUT \
"ReUnix Terminal - HYBRID application\n\n" \
"Modern layer: KDE 1.1.2 kvt terminal emulator (Qt 1.44, third-party).\n" \
"Original tool: AT&T UNIX System V /bin/sh (sh.sl 1.1 1.0, 10/31/92).\n\n" \
"kvt supplies the graphical terminal and runs the original System V shell."

#define REUNIX_APPS_ABOUT \
"ReUnix Application Launcher - provenance legend\n\n" \
"ORIGINAL: an AT&T UNIX System V application supplied by the UnixWare 1.0\n" \
"  guest image (/usr/bin/ed, /usr/bin/vi, /bin/sh, /usr/bin/sed, /usr/bin/awk,\n" \
"  /usr/sbin/tar, /usr/bin/cpio, /usr/bin/compress, /usr/bin/ls, ...).\n\n" \
"MODERN: a KDE 1.1.2 component built with g++ 2.95.3 and Qt 1.44\n" \
"  (kwm, kpanel, krootwm, kstart, kvt). Upstream KDE/Qt is third-party C++.\n\n" \
"HYBRID: a ReUnix C11 / Xlib front-end that launches and drives the real\n" \
"  original AT&T System V tool:\n" \
"  - ReUnix Editor   -> /usr/bin/ed (line-editing commands over a pipe)\n" \
"  - ReUnix Terminal -> kvt running /bin/sh\n" \
"  - ReUnix Files    -> /usr/bin/ls, cp, mv, mkdir, rm, tar, compress\n\n" \
"No original Unix tool has been rewritten or replaced."

#define REUNIX_LABEL_HYBRID   "[HYBRID]  C11 Xlib front-end + original AT&T System V tool"
#define REUNIX_LABEL_ORIGINAL "[ORIGINAL]  AT&T UNIX System V tool"
#define REUNIX_LABEL_MODERN   "[MODERN]  KDE 1.1.2 component"

/*
 * Run argv[0] with piped stdio. When stdin_text is non-NULL it is written to
 * the child's stdin. stdout and stderr are captured together in out.
 * Returns the child's exit status through exit_code.
 */
static int reunix_run(const char *const argv[], const char *stdin_text,
                      char *out, size_t outcap, int *exit_code)
{
    int inpipe[2];
    int outpipe[2];
    pid_t pid;
    size_t used;
    char buf[1024];
    int n;
    int status;

    if (out && outcap > 0)
        out[0] = '\0';
    if (exit_code)
        *exit_code = -1;
    if (pipe(inpipe) != 0)
        return -1;
    if (pipe(outpipe) != 0) {
        close(inpipe[0]);
        close(inpipe[1]);
        return -1;
    }
    pid = fork();
    if (pid < 0) {
        close(inpipe[0]);
        close(inpipe[1]);
        close(outpipe[0]);
        close(outpipe[1]);
        return -1;
    }
    if (pid == 0) {
        dup2(inpipe[0], 0);
        close(inpipe[0]);
        close(inpipe[1]);
        dup2(outpipe[1], 1);
        dup2(outpipe[1], 2);
        close(outpipe[0]);
        close(outpipe[1]);
        execv(argv[0], (char *const *)argv);
        _exit(127);
    }
    close(inpipe[0]);
    close(outpipe[1]);
    if (stdin_text && stdin_text[0]) {
        const char *p = stdin_text;
        size_t left = strlen(stdin_text);
        while (left > 0) {
            ssize_t w = write(inpipe[1], p, left);
            if (w <= 0)
                break;
            p += w;
            left -= (size_t)w;
        }
    }
    close(inpipe[1]);
    used = 0;
    while ((n = read(outpipe[0], buf, sizeof(buf))) > 0) {
        if (out && outcap > 1 && used < outcap - 1) {
            size_t room = outcap - 1 - used;
            size_t take = (size_t)n;
            if (take > room)
                take = room;
            memcpy(out + used, buf, take);
            used += take;
            out[used] = '\0';
        }
    }
    close(outpipe[0]);
    status = 0;
    if (waitpid(pid, &status, 0) < 0)
        return -1;
    if (exit_code) {
        if (WIFEXITED(status))
            *exit_code = WEXITSTATUS(status);
        else
            *exit_code = -2;
    }
    return 0;
}

static int reunix_shell(const char *command, char *out, size_t outcap, int *exit_code)
{
    const char *argv[4];
    argv[0] = REUNIX_SH_PATH;
    argv[1] = "-c";
    argv[2] = command;
    argv[3] = 0;
    return reunix_run(argv, 0, out, outcap, exit_code);
}

static pid_t reunix_spawn(const char *const argv[], int detach)
{
    pid_t pid = fork();
    if (pid == 0) {
        if (detach)
            setsid();
        execv(argv[0], (char *const *)argv);
        _exit(127);
    }
    return pid;
}

static long reunix_read_file(const char *path, char *buf, size_t cap)
{
    FILE *f;
    size_t used;
    size_t n;
    if (!buf || cap == 0)
        return -1;
    buf[0] = '\0';
    f = fopen(path, "rb");
    if (!f)
        return -1;
    used = 0;
    while (used < cap - 1) {
        n = fread(buf + used, 1, cap - 1 - used, f);
        if (n == 0)
            break;
        used += n;
    }
    buf[used] = '\0';
    fclose(f);
    return (long)used;
}

static int reunix_ensure_file(const char *path)
{
    FILE *f = fopen(path, "a");
    if (!f)
        return -1;
    fclose(f);
    return 0;
}

#endif
