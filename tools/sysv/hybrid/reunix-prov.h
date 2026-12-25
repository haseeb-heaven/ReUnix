/*
 * ReUnix hybrid application provenance and child-process helpers.
 * Runs inside the UnixWare 1.0 (AT&T SVR4.2-derived) guest as part of the
 * KDE 1.1.2 / Qt 1.44 hybrid track. Not part of historical Unix sources.
 */
#ifndef REUNIX_PROV_H
#define REUNIX_PROV_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <qdialog.h>
#include <qlabel.h>
#include <qpushbutton.h>
#include <qstring.h>

#define REUNIX_ED_PATH      "/usr/bin/ed"
#define REUNIX_SH_PATH      "/bin/sh"
#define REUNIX_LS_PATH      "/usr/bin/ls"
#define REUNIX_TAR_PATH     "/usr/sbin/tar"
#define REUNIX_COMPRESS     "/usr/bin/compress"
#define REUNIX_UNCOMPRESS   "/usr/bin/uncompress"

#define REUNIX_ED_ABOUT \
"ReUnix Editor - HYBRID application\n\n" \
"Modern layer: KDE 1.1.2 desktop (kwm/kpanel) with Qt 1.44 widgets.\n" \
"Original tool: AT&T UNIX System V /usr/bin/ed (Univel ed.sl 1.1 1.0, 10/31/92).\n\n" \
"The KDE window passes edit commands (line addressing, change, write, quit) to\n" \
"the real /usr/bin/ed binary through a pipe and saves the result with ed's w command.\n" \
"There is no reimplementation of the editor engine."

#define REUNIX_FM_ABOUT \
"ReUnix Files - HYBRID application\n\n" \
"Modern layer: KDE 1.1.2 desktop (kwm/kpanel) with Qt 1.44 widgets.\n" \
"Original tools: AT&T UNIX System V /usr/bin/ls, /usr/bin/cp, /usr/bin/mv,\n" \
"/usr/bin/mkdir, /usr/bin/rm, /usr/sbin/tar, /usr/bin/compress, /usr/bin/uncompress.\n\n" \
"Every file operation is executed by the original AT&T Unix binaries; the\n" \
"KDE window only collects arguments, launches the tool and shows its output."

#define REUNIX_TERM_ABOUT \
"ReUnix Terminal - HYBRID application\n\n" \
"Modern layer: KDE 1.1.2 kvt terminal emulator (Qt 1.44).\n" \
"Original tool: AT&T UNIX System V /bin/sh (sh.sl 1.1 1.0, 10/31/92).\n\n" \
"kvt supplies the graphical terminal and runs the original System V shell."

#define REUNIX_LABEL_HYBRID  "[HYBRID]  KDE 1.1.2 front-end + original AT&T System V tool"
#define REUNIX_LABEL_ORIGINAL "[ORIGINAL]  AT&T UNIX System V tool"
#define REUNIX_LABEL_MODERN  "[MODERN]  KDE 1.1.2 component"

struct ReunixRunResult {
    QString output;
    int exit_code;
};

/*
 * Run argv[0] with piped stdio. When stdin_text is non-NULL it is written to
 * the child's stdin; stdout and stderr are captured together.
 */
static ReunixRunResult reunix_run(const char *const argv[], const char *stdin_text)
{
    ReunixRunResult r;
    r.output = "";
    r.exit_code = -1;

    int inpipe[2];
    int outpipe[2];
    if (pipe(inpipe) != 0 || pipe(outpipe) != 0) {
        r.output = strerror(errno);
        return r;
    }

    pid_t pid = fork();
    if (pid < 0) {
        r.output = strerror(errno);
        close(inpipe[0]); close(inpipe[1]);
        close(outpipe[0]); close(outpipe[1]);
        return r;
    }
    if (pid == 0) {
        dup2(inpipe[0], 0);
        close(inpipe[0]); close(inpipe[1]);
        dup2(outpipe[1], 1);
        dup2(outpipe[1], 2);
        close(outpipe[0]); close(outpipe[1]);
        execv(argv[0], (char *const *)argv);
        _exit(127);
    }

    close(inpipe[0]);
    close(outpipe[1]);
    if (stdin_text && stdin_text[0]) {
        const char *p = stdin_text;
        int left = (int)strlen(stdin_text);
        while (left > 0) {
            int n = (int)write(inpipe[1], p, left);
            if (n <= 0) break;
            p += n;
            left -= n;
        }
    }
    close(inpipe[1]);

    char buf[1024];
    int n;
    while ((n = (int)read(outpipe[0], buf, sizeof(buf) - 1)) > 0) {
        buf[n] = 0;
        r.output += buf;
    }
    close(outpipe[0]);

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status))
        r.exit_code = WEXITSTATUS(status);
    else
        r.exit_code = -2;
    return r;
}

static ReunixRunResult reunix_shell(const char *command)
{
    const char *argv[4];
    argv[0] = REUNIX_SH_PATH;
    argv[1] = "-c";
    argv[2] = command;
    argv[3] = 0;
    return reunix_run(argv, 0);
}

static void reunix_about(QWidget *parent, const char *caption, const char *text)
{
    QDialog dlg(parent, "reunix_about", TRUE);
    dlg.setCaption(caption);
    dlg.resize(620, 300);
    QLabel *lbl = new QLabel(text, &dlg);
    lbl->setGeometry(16, 16, 588, 230);
    QPushButton *ok = new QPushButton("Close", &dlg);
    ok->setGeometry(260, 256, 100, 30);
    QObject::connect(ok, SIGNAL(clicked()), &dlg, SLOT(accept()));
    dlg.exec();
}

#endif
