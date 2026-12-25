/*
 * ReUnix Files - HYBRID KDE 1.1.2 / Qt 1.44 utility driving the original
 * AT&T UNIX System V ls, cp, mv, mkdir, rm, tar, compress and uncompress.
 * Every operation is executed by the real Unix binaries in /usr/bin.
 */
#include <qapplication.h>
#include <qwidget.h>
#include <qmultilinedit.h>
#include <qlineedit.h>
#include <qlabel.h>
#include <qpushbutton.h>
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

class FmWindow : public QWidget {
public:
    FmWindow(const char *startDir);
    void runTool(const char *cmd);
    void doList();
    void doCopy();
    void doMove();
    void doMkdir();
    void doDelete();
    void doTar();
    void doCompress();
    void doUncompress();
    QLineEdit *dirEdit;
    QLineEdit *srcEdit;
    QLineEdit *dstEdit;
    QMultiLineEdit *log;
    QLabel *status;
};

static bool safe_arg(const char *s)
{
    if (!s || !*s) return false;
    for (const char *p = s; *p; p++) {
        if (*p == '\'' || *p == ';' || *p == '`' || *p == '\n' || *p == '\r')
            return false;
    }
    return true;
}

static void cb_list(void *d) { ((FmWindow *)d)->doList(); }
static void cb_copy(void *d) { ((FmWindow *)d)->doCopy(); }
static void cb_move(void *d) { ((FmWindow *)d)->doMove(); }
static void cb_mkdir(void *d) { ((FmWindow *)d)->doMkdir(); }
static void cb_delete(void *d) { ((FmWindow *)d)->doDelete(); }
static void cb_tar(void *d) { ((FmWindow *)d)->doTar(); }
static void cb_compress(void *d) { ((FmWindow *)d)->doCompress(); }
static void cb_uncompress(void *d) { ((FmWindow *)d)->doUncompress(); }
static void cb_about(void *d)
{
    reunix_about((QWidget *)d, "[HYBRID] About ReUnix Files", REUNIX_FM_ABOUT);
}

FmWindow::FmWindow(const char *startDir)
{
    setCaption("[HYBRID] ReUnix Files - KDE 1.1.2 / Qt 1.44 + AT&T System V ls/cp/mv/tar/compress");
    resize(840, 640);

    QLabel *prov = new QLabel("[HYBRID] KDE front-end driving the original AT&T System V ls, cp, mv, mkdir, rm, tar, compress",
                              this);
    prov->setGeometry(12, 8, 820, 22);

    QLabel *dl = new QLabel("Directory:", this);
    dl->setGeometry(12, 38, 70, 22);
    dirEdit = new QLineEdit(this);
    dirEdit->setGeometry(88, 38, 520, 26);
    dirEdit->setText(startDir);
    ReunixButton *bList = new ReunixButton("List (ls)", cb_list, this, this);
    bList->setGeometry(618, 38, 100, 26);

    QLabel *sl = new QLabel("Source:", this);
    sl->setGeometry(12, 72, 70, 22);
    srcEdit = new QLineEdit(this);
    srcEdit->setGeometry(88, 72, 520, 26);

    QLabel *tl = new QLabel("Target:", this);
    tl->setGeometry(12, 104, 70, 22);
    dstEdit = new QLineEdit(this);
    dstEdit->setGeometry(88, 104, 520, 26);

    int bx = 12, by = 142;
    ReunixButton *bCopy = new ReunixButton("Copy (cp)", cb_copy, this, this);
    bCopy->setGeometry(bx, by, 96, 28); bx += 100;
    ReunixButton *bMove = new ReunixButton("Move (mv)", cb_move, this, this);
    bMove->setGeometry(bx, by, 96, 28); bx += 100;
    ReunixButton *bMk = new ReunixButton("Mkdir", cb_mkdir, this, this);
    bMk->setGeometry(bx, by, 96, 28); bx += 100;
    ReunixButton *bDel = new ReunixButton("Delete (rm)", cb_delete, this, this);
    bDel->setGeometry(bx, by, 96, 28); bx += 100;
    ReunixButton *bTar = new ReunixButton("Tar (tar)", cb_tar, this, this);
    bTar->setGeometry(bx, by, 96, 28); bx += 100;
    ReunixButton *bComp = new ReunixButton("Compress", cb_compress, this, this);
    bComp->setGeometry(bx, by, 96, 28); bx += 100;
    ReunixButton *bUnc = new ReunixButton("Uncompress", cb_uncompress, this, this);
    bUnc->setGeometry(bx, by, 96, 28); bx += 100;
    ReunixButton *bAbout = new ReunixButton("About / Help", cb_about, this, this);
    bAbout->setGeometry(bx, by, 96, 28);

    status = new QLabel("Ready.", this);
    status->setGeometry(12, 180, 820, 22);

    log = new QMultiLineEdit(this);
    log->setGeometry(12, 210, 816, 420);
    log->setReadOnly(TRUE);
    log->setFont(QFont("courier", 10));

    doList();
}

void FmWindow::runTool(const char *cmd)
{
    log->append("$ ");
    log->append(cmd);
    ReunixRunResult r = reunix_shell(cmd);
    if (r.output.length() > 0)
        log->append(r.output);
    char rc[64];
    sprintf(rc, "[exit %d]", r.exit_code);
    log->append(rc);
    log->append("");
}

void FmWindow::doList()
{
    const char *d = dirEdit->text();
    if (!safe_arg(d)) { status->setText("Invalid directory name."); return; }
    char cmd[1024];
    sprintf(cmd, "%s -la '%s'", REUNIX_LS_PATH, d);
    runTool(cmd);
    status->setText("Directory listing produced by original AT&T System V /usr/bin/ls.");
}

void FmWindow::doCopy()
{
    const char *s = srcEdit->text();
    const char *t = dstEdit->text();
    if (!safe_arg(s) || !safe_arg(t)) { status->setText("Invalid source or target."); return; }
    char cmd[1024];
    sprintf(cmd, "/usr/bin/cp -p '%s' '%s'", s, t);
    runTool(cmd);
    status->setText("Copy executed by original AT&T System V /usr/bin/cp.");
}

void FmWindow::doMove()
{
    const char *s = srcEdit->text();
    const char *t = dstEdit->text();
    if (!safe_arg(s) || !safe_arg(t)) { status->setText("Invalid source or target."); return; }
    char cmd[1024];
    sprintf(cmd, "/usr/bin/mv '%s' '%s'", s, t);
    runTool(cmd);
    status->setText("Move executed by original AT&T System V /usr/bin/mv.");
}

void FmWindow::doMkdir()
{
    const char *t = dstEdit->text();
    if (!safe_arg(t)) { status->setText("Invalid directory name."); return; }
    char cmd[1024];
    sprintf(cmd, "/usr/bin/mkdir '%s'", t);
    runTool(cmd);
    status->setText("Directory created by original AT&T System V /usr/bin/mkdir.");
}

void FmWindow::doDelete()
{
    const char *s = srcEdit->text();
    if (!safe_arg(s)) { status->setText("Invalid file name."); return; }
    char cmd[1024];
    sprintf(cmd, "/usr/bin/rm -f '%s'", s);
    runTool(cmd);
    status->setText("Delete executed by original AT&T System V /usr/bin/rm.");
}

void FmWindow::doTar()
{
    const char *s = srcEdit->text();
    const char *t = dstEdit->text();
    if (!safe_arg(s) || !safe_arg(t)) { status->setText("Invalid source or archive name."); return; }
    char cmd[1024];
    sprintf(cmd, "%s -cf '%s' '%s'", REUNIX_TAR_PATH, t, s);
    runTool(cmd);
    status->setText("Archive created by original AT&T System V /usr/sbin/tar.");
}

void FmWindow::doCompress()
{
    const char *s = srcEdit->text();
    if (!safe_arg(s)) { status->setText("Invalid file name."); return; }
    char cmd[1024];
    sprintf(cmd, "%s -f '%s'", REUNIX_COMPRESS, s);
    runTool(cmd);
    status->setText("Compression executed by original AT&T System V /usr/bin/compress.");
}

void FmWindow::doUncompress()
{
    const char *s = srcEdit->text();
    if (!safe_arg(s)) { status->setText("Invalid file name."); return; }
    char cmd[1024];
    sprintf(cmd, "%s -f '%s'", REUNIX_UNCOMPRESS, s);
    runTool(cmd);
    status->setText("Decompression executed by original AT&T System V /usr/bin/uncompress.");
}

int main(int argc, char **argv)
{
    QApplication a(argc, argv);
    const char *dir = "/work/hybrid";
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] != '-')
            dir = argv[i];
    }
    FmWindow *w = new FmWindow(dir);
    w->show();
    return a.exec();
}
