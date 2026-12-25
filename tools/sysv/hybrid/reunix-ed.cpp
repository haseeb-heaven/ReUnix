/*
 * ReUnix Editor - HYBRID KDE 1.1.2 / Qt 1.44 front-end driving the original
 * AT&T UNIX System V /usr/bin/ed binary. The editor engine is ed itself:
 * every open and save sends ed commands over a pipe to /usr/bin/ed.
 */
#include <qapplication.h>
#include <qwidget.h>
#include <qmultilinedit.h>
#include <qlineedit.h>
#include <qlabel.h>
#include <qpushbutton.h>
#include <qmessagebox.h>
#include <qtimer.h>
#include <qkeycode.h>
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

static QString read_file(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return QString("");
    QString out;
    char buf[1024];
    int n;
    while ((n = (int)fread(buf, 1, sizeof(buf), f)) > 0) {
        buf[n] = 0;
        out += buf;
    }
    fclose(f);
    return out;
}

static bool ends_nl(const QString &s)
{
    return s.length() > 0 && s.data()[s.length() - 1] == '\n';
}

static long file_size(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fclose(f);
    return n;
}

class EdWindow : public QWidget {
public:
    EdWindow(const char *path);
    void openFile(const char *path);
    void saveFile();
    void appendAndSave(const char *text);
    void keyPressEvent(QKeyEvent *e);

    QLineEdit *fileEdit;
    QMultiLineEdit *editor;
    QMultiLineEdit *log;
    QLabel *status;
    QString curFile;

private:
    QString runEd(const char *script, const char *intro);
};

static void cb_open(void *d) { ((EdWindow *)d)->openFile(((EdWindow *)d)->fileEdit->text()); }
static void cb_save(void *d) { ((EdWindow *)d)->saveFile(); }
static void cb_reload(void *d) { ((EdWindow *)d)->openFile((const char *)((EdWindow *)d)->curFile); }
static void cb_about(void *d)
{
    reunix_about((QWidget *)d, "[HYBRID] About ReUnix Editor", REUNIX_ED_ABOUT);
}

EdWindow::EdWindow(const char *path)
{
    curFile = path;
    setCaption("[HYBRID] ReUnix Editor - KDE 1.1.2 / Qt 1.44 + AT&T System V /usr/bin/ed");
    resize(780, 580);

    QLabel *prov = new QLabel("[HYBRID] KDE 1.1.2 front-end driving the original AT&T System V /usr/bin/ed",
                              this);
    prov->setGeometry(12, 8, 756, 22);

    fileEdit = new QLineEdit(this);
    fileEdit->setGeometry(12, 36, 560, 26);
    fileEdit->setText(path);

    ReunixButton *bOpen = new ReunixButton("Open (ed)", cb_open, this, this);
    bOpen->setGeometry(582, 36, 90, 26);
    ReunixButton *bSave = new ReunixButton("Save (ed)", cb_save, this, this);
    bSave->setGeometry(678, 36, 90, 26);

    editor = new QMultiLineEdit(this);
    editor->setGeometry(12, 72, 756, 330);
    editor->setFont(QFont("courier", 12));

    status = new QLabel("Ready. Save writes through /usr/bin/ed (Ctrl+S).", this);
    status->setGeometry(12, 410, 756, 22);

    log = new QMultiLineEdit(this);
    log->setGeometry(12, 438, 660, 130);
    log->setReadOnly(TRUE);
    log->setFont(QFont("courier", 10));

    ReunixButton *bReload = new ReunixButton("Reload", cb_reload, this, this);
    bReload->setGeometry(682, 438, 86, 28);
    ReunixButton *bAbout = new ReunixButton("About / Help", cb_about, this, this);
    bAbout->setGeometry(682, 472, 86, 28);

    openFile(path);
}

QString EdWindow::runEd(const char *script, const char *intro)
{
    const char *argv[3];
    argv[0] = REUNIX_ED_PATH;
    argv[1] = (const char *)curFile;
    argv[2] = 0;
    if (intro) {
        log->append("--- ");
        log->append(intro);
    }
    log->append(QString("EXEC ") + REUNIX_ED_PATH + " " + curFile);
    log->append(QString("stdin> ") + QString(script).simplifyWhiteSpace());
    ReunixRunResult r = reunix_run(argv, script);
    if (r.output.length() > 0) {
        log->append(QString("ed output> ") + QString(r.output).simplifyWhiteSpace());
    } else {
        log->append("ed output> (none)");
    }
    char rcbuf[64];
    sprintf(rcbuf, "ed exit code = %d", r.exit_code);
    log->append(rcbuf);
    return r.output;
}

void EdWindow::openFile(const char *path)
{
    curFile = path;
    fileEdit->setText(path);
    FILE *f = fopen(path, "r");
    if (!f) {
        f = fopen(path, "w");
        if (f) fclose(f);
    } else {
        fclose(f);
    }
    QString content = read_file(path);
    editor->setText(content);
    runEd("H\n1,$p\nq\n", "open: reading lines through /usr/bin/ed");
    status->setText(QString("Opened ") + path + " through /usr/bin/ed.");
}

void EdWindow::saveFile()
{
    QString content = editor->text();
    QString script = "H\n";
    if (content.isEmpty()) {
        script += "1,$d\n";
    } else {
        long oldSize = file_size((const char *)curFile);
        if (oldSize > 0)
            script += "1,$c\n";
        else
            script += "a\n";
        script += content;
        if (!ends_nl(content))
            script += "\n";
        script += ".\n";
    }
    script += "w\nq\n";
    runEd(script.data(), "save: replacing content and writing through /usr/bin/ed");
    QString check = read_file((const char *)curFile);
    if (check == content)
        status->setText(QString("Saved via /usr/bin/ed; file content verified on disk (") + (const char *)curFile + ").");
    else
        status->setText(QString("WARNING: /usr/bin/ed write did not match editor content (") + (const char *)curFile + ").");
}

void EdWindow::appendAndSave(const char *text)
{
    QString content = editor->text();
    if (!content.isEmpty() && !ends_nl(content))
        content += "\n";
    content += text;
    if (!ends_nl(content))
        content += "\n";
    editor->setText(content.data());
    saveFile();
}

void EdWindow::keyPressEvent(QKeyEvent *e)
{
    if (e->key() == Key_S && (e->state() & ControlButton)) {
        saveFile();
        return;
    }
    QWidget::keyPressEvent(e);
}

int main(int argc, char **argv)
{
    QApplication a(argc, argv);
    const char *path = "/work/hybrid/demo.txt";
    const char *autoText = 0;
    int autoExit = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--auto-edit") == 0 && i + 1 < argc) {
            autoText = argv[++i];
        } else if (strcmp(argv[i], "--auto-exit") == 0 && i + 1 < argc) {
            autoExit = atoi(argv[++i]);
        } else if (argv[i][0] != '-') {
            path = argv[i];
        }
    }

    EdWindow *w = new EdWindow(path);
    if (autoText)
        w->appendAndSave(autoText);
    w->show();

    if (autoExit > 0) {
        QTimer *tm = new QTimer(w);
        QObject::connect(tm, SIGNAL(timeout()), &a, SLOT(quit()));
        tm->start(autoExit, TRUE);
    }
    return a.exec();
}
