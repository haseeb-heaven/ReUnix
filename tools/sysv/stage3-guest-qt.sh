#!/bin/sh
# Stage 3 guest-side Qt 1.44 build for UnixWare 1.0 (SVR4.2-derived).
# Expects /opt/gcc295 (g++ 2.95.3), /usr/X/include headers and libXpm,
# and /usr/lib/libcompat.so from stage3-guest-toolchain.sh.
set -x
ulimit -f 100000
ulimit -d unlimited
PATH=/opt/gcc295/bin:/work/src/qt-1.44/bin:$PATH
export PATH
QTDIR=/work/src/qt-1.44
export QTDIR

cd /work/src/qt-1.44
sed -e 's|^SYSCONF_CXXFLAGS_X11.*|SYSCONF_CXXFLAGS_X11 = -I/usr/X/include|' \
    -e 's|^SYSCONF_LFLAGS_X11.*|SYSCONF_LFLAGS_X11 = -L/usr/X/lib|' \
    -e 's|^SYSCONF_LIBS_X11.*|SYSCONF_LIBS_X11 = -lX11 -lXext -lXpm|' \
    -e 's|^SYSCONF_LIBS[[:space:]]*=.*|SYSCONF_LIBS = -lsocket -lnsl -lcompat -lc|' \
    configs/unixware-g++-shared > /tmp/uwconfig
cp /tmp/uwconfig configs/unixware-g++-shared
/opt/bin/gmake unixware-g++-shared > /work/qt-config.log 2>&1
/opt/bin/gmake moc src > /work/qt-build.log 2>&1

# Tiny Qt widget test.
mkdir -p /work/qttest
cd /work/qttest
cat > main.cpp <<'EOF'
#include <qapplication.h>
#include <qlabel.h>
#include <qpushbutton.h>
#include <qwidget.h>
int main(int argc, char **argv)
{
    QApplication a(argc, argv);
    QWidget w;
    w.setCaption("ReUnix Qt 1.44 test");
    w.resize(360, 180);
    QLabel *l = new QLabel("Hello from Qt 1.44 on UnixWare 1.0 (SVR4.2)", &w);
    l->setGeometry(20, 20, 320, 30);
    QPushButton *b = new QPushButton("AT&T System V + Qt 1.44", &w);
    b->setGeometry(20, 70, 320, 40);
    QObject::connect(b, SIGNAL(clicked()), &a, SLOT(quit()));
    w.show();
    return a.exec();
}
EOF
g++ -D_UNIXWARE -I/work/src/qt-1.44/include -I/usr/X/include -o qt_test main.cpp \
    -L/work/src/qt-1.44/lib -L/usr/X/lib -lqt -lX11 -lXext -lXpm -lsocket -lnsl > /work/qttest-build.log 2>&1
# Start a standalone X server (kills xdm/login first) and run the test.
DISPLAY=:0
export DISPLAY
LD_LIBRARY_PATH=/work/src/qt-1.44/lib:/usr/X/lib
export LD_LIBRARY_PATH
/usr/X/bin/X :0 -xnetaccess on > /work/xserver.log 2>&1 &
sleep 5
./qt_test > /work/qttest-run.log 2>&1 &
sleep 5
echo "Qt 1.44 build and widget test launched on :0"
