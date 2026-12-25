/*
 * ReUnix Application Launcher - standalone KDE 1.1.2 / Qt 1.44 launcher that
 * labels every entry ORIGINAL (AT&T Unix), MODERN (KDE) or HYBRID (KDE
 * front-end driving an original Unix tool). Runs on UnixWare 1.0 in QEMU.
 */
#include <qapplication.h>
#include <qwidget.h>
#include <qlabel.h>
#include <qpushbutton.h>
#include <qmessagebox.h>
#include "reunix-prov.h"

typedef void (*ReunixAction)(void *);

class ReunixButton : public QPushButton {
public:
    ReunixButton(const char *text, ReunixAction a, void *d, QWidget *parent = 0)
        : QPushButton(text, parent), act(a), data(d) { }
protected:
    void mousePressEvent(QMouseEvent *) { if (act) act(data); }
private:
    ReunixAction act;
    void *data;
};

struct LaunchSpec {
    const char *kind;
    const char *label;
    const char *argv[16];
    const char *info;
};

static LaunchSpec specs[] = {
    { "ORIGINAL",
      "ORIGINAL - ed (/usr/bin/ed, AT&T System V)",
      { "/work/hybrid/bin/kvt", "-vt_bg", "black", "-vt_fg", "white", "-T", "[ORIGINAL] ed - AT&T System V /usr/bin/ed",
        "-e", "/usr/bin/ed", "/work/hybrid/ed_scratch.txt", 0 },
      0 },
    { "ORIGINAL",
      "ORIGINAL - vi (/usr/bin/vi, AT&T System V)",
      { "/work/hybrid/bin/kvt", "-vt_bg", "black", "-vt_fg", "white", "-T", "[ORIGINAL] vi - AT&T System V /usr/bin/vi",
        "-e", "/usr/bin/vi", "/work/hybrid/vi_scratch.txt", 0 },
      0 },
    { "ORIGINAL",
      "ORIGINAL - sh (/bin/sh, AT&T System V)",
      { "/work/hybrid/bin/kvt", "-vt_bg", "black", "-vt_fg", "white", "-T", "[ORIGINAL] sh - AT&T System V /bin/sh",
        "-e", "/bin/sh", 0 },
      0 },
    { "MODERN",
      "MODERN - kwm (KDE 1.1.2 Window Manager)",
      { 0 },
      "MODERN layer: KDE 1.1.2 kwm window manager.\n\nkwm is already running as the desktop window manager.\nIt is not an AT&T Unix component; it is the modern KDE layer." },
    { "MODERN",
      "MODERN - kpanel (KDE 1.1.2 Panel)",
      { 0 },
      "MODERN layer: KDE 1.1.2 kpanel desktop panel.\n\nkpanel provides the KDE panel and application menu.\nIt is not an AT&T Unix component; it is the modern KDE layer." },
    { "HYBRID",
      "HYBRID - ReUnix Editor (KDE + /usr/bin/ed)",
      { "/work/hybrid/bin/reunix-ed", "/work/hybrid/demo.txt", 0 },
      0 },
    { "HYBRID",
      "HYBRID - ReUnix Terminal (kvt + /bin/sh)",
      { "/work/hybrid/bin/kvt", "-vt_bg", "black", "-vt_fg", "white", "-T", "[HYBRID] ReUnix Terminal - kvt + AT&T System V /bin/sh",
        "-e", "/bin/sh", 0 },
      0 },
    { "HYBRID",
      "HYBRID - ReUnix Files (KDE + ls/cp/mv/tar/compress)",
      { "/work/hybrid/bin/reunix-fm", "/work/hybrid", 0 },
      0 }
};

static const int NSPECS = sizeof(specs) / sizeof(specs[0]);

static void launch_action(void *d)
{
    LaunchSpec *s = (LaunchSpec *)d;
    if (s->argv[0] == 0) {
        QMessageBox::information(0, "[MODERN] KDE 1.1.2 component", s->info);
        return;
    }
    pid_t pid = fork();
    if (pid == 0) {
        execv(s->argv[0], (char *const *)s->argv);
        _exit(127);
    }
}

static void about_action(void *)
{
    const char *text =
        "ReUnix Application Launcher - provenance legend\n\n"
        "ORIGINAL: an AT&T UNIX System V application supplied by the UnixWare 1.0\n"
        "  guest image (/usr/bin/ed, /usr/bin/vi, /bin/sh, /usr/bin/sed, /usr/bin/awk,\n"
        "  /usr/sbin/tar, /usr/bin/cpio, /usr/bin/compress, /usr/bin/ls, ...).\n\n"
        "MODERN: a KDE 1.1.2 component built with g++ 2.95.3 and Qt 1.44\n"
        "  (kwm, kpanel, krootwm, kstart, kvt).\n\n"
        "HYBRID: a KDE 1.1.2 / Qt 1.44 front-end that launches and drives the real\n"
        "  original AT&T System V tool:\n"
        "  - ReUnix Editor  -> /usr/bin/ed (line-editing commands over a pipe)\n"
        "  - ReUnix Terminal -> kvt running /bin/sh\n"
        "  - ReUnix Files   -> /usr/bin/ls, cp, mv, mkdir, rm, tar, compress\n\n"
        "No original Unix tool has been rewritten or replaced.";
    QMessageBox::about(0, "About ReUnix Applications - ORIGINAL / MODERN / HYBRID", text);
}

int main(int argc, char **argv)
{
    QApplication a(argc, argv);
    QWidget *w = new QWidget();
    w->setCaption("ReUnix Applications - ORIGINAL / MODERN / HYBRID provenance launcher");
    w->resize(700, 570);

    QLabel *title = new QLabel("ReUnix Applications - ORIGINAL | MODERN | HYBRID", w);
    title->setGeometry(16, 10, 660, 24);
    QLabel *sub = new QLabel("AT&T UNIX System V + KDE 1.1.2 desktop: every entry names its provenance.", w);
    sub->setGeometry(16, 34, 660, 22);

    QLabel *l1 = new QLabel("ORIGINAL - AT&T UNIX System V applications (source: UnixWare 1.0)", w);
    l1->setGeometry(16, 62, 660, 22);
    QLabel *l2 = new QLabel("MODERN - KDE 1.1.2 desktop components (Qt 1.44)", w);
    l2->setGeometry(16, 220, 660, 22);
    QLabel *l3 = new QLabel("HYBRID - KDE front-end driving the original AT&T System V tool", w);
    l3->setGeometry(16, 334, 660, 22);

    int originalIdx[3] = { 0, 1, 2 };
    int modernIdx[2] = { 3, 4 };
    int hybridIdx[3] = { 5, 6, 7 };

    int y = 88;
    for (int i = 0; i < 3; i++) {
        ReunixButton *b = new ReunixButton(specs[originalIdx[i]].label, launch_action, &specs[originalIdx[i]], w);
        b->setGeometry(28, y, 640, 30);
        y += 40;
    }
    y = 246;
    for (int i = 0; i < 2; i++) {
        ReunixButton *b = new ReunixButton(specs[modernIdx[i]].label, launch_action, &specs[modernIdx[i]], w);
        b->setGeometry(28, y, 640, 30);
        y += 40;
    }
    y = 360;
    for (int i = 0; i < 3; i++) {
        ReunixButton *b = new ReunixButton(specs[hybridIdx[i]].label, launch_action, &specs[hybridIdx[i]], w);
        b->setGeometry(28, y, 640, 30);
        y += 40;
    }

    ReunixButton *about = new ReunixButton("About / Help - provenance legend", about_action, 0, w);
    about->setGeometry(28, 488, 300, 32);
    ReunixButton *quit = new ReunixButton("Close launcher", 0, 0, w);
    quit->setGeometry(390, 488, 180, 32);
    QObject::connect(quit, SIGNAL(clicked()), &a, SLOT(quit()));

    QLabel *foot = new QLabel("Original binaries: /usr/bin/ed /usr/bin/vi /bin/sh /usr/bin/sed /usr/bin/awk /usr/sbin/tar /usr/bin/cpio /usr/bin/compress", w);
    foot->setGeometry(16, 530, 670, 22);

    w->show();
    return a.exec();
}
