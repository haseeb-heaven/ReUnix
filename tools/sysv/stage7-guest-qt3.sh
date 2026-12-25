#!/bin/sh
# Stage 7 guest-side Qt 3.3.8 attempt for UnixWare 1.0 (SVR4.2) on the
# SVMMLIM-fixed Stage 4 guest (g++ 2.95.3, X11R5).
#
# Observed on this guest:
#  * configure and qmake build (Stage 5 failed in qmake unixmake2.cpp because
#    SVMMLIM was still 16 MiB);
#  * every library translation unit compiles at -O0;
#  * the final libqt.so.3.3.8 link fails with GNU ld
#    "failed to set dynamic section sizes: Memory exhausted" (~25 MB user
#    memory ceiling in the guest).
#
# Guest-side prerequisites:
#  * SVR4.2 has no split(1): a small C split implementation is installed as
#    /usr/bin/split (Qt configure splits the project list for awk);
#  * strtoll/strtoull and gettimeofday compat functions/prototypes;
#  * mkspecs/unixware-g++/qmake.conf: QMAKE_INCDIR_X11 = /usr/X/include,
#    QMAKE_CFLAGS_RELEASE = -O0 (the -O2 default exhausts memory on
#    kernel/qrichtext.cpp).
set -x
ulimit -f 100000
ulimit -d unlimited
ulimit -v unlimited

TFTP_HOST=${TFTP_HOST:-192.168.1.10}
PATH=/opt/gcc295/bin:/opt/bin:$PATH
export PATH
QTDIR=/work/q3/qt-x11-free-3.3.8
mkdir -p /work/q3
cd /work/q3 || exit 1

get_tftp() {
    ( cd /work/q3 && tftp $TFTP_HOST <<EOF
binary
get $1 /work/q3/$1
quit
EOF
    )
}

if [ ! -f qt-x11-free-3.3.8.tar.gz ]; then
    for p in aa ab ac ad ae af; do get_tftp qt3.part.$p; done
    cat qt3.part.a? > qt-x11-free-3.3.8.tar.gz
fi
if [ ! -d "$QTDIR" ]; then
    gzip -dc qt-x11-free-3.3.8.tar.gz | tar xf - -C /work/q3
fi

cd $QTDIR || exit 1
sed 's|^QMAKE_INCDIR_X11.*|QMAKE_INCDIR_X11 = /usr/X/include|' \
    mkspecs/unixware-g++/qmake.conf > /tmp/qmc1
sed 's|^QMAKE_CFLAGS_RELEASE.*|QMAKE_CFLAGS_RELEASE = -O0|' /tmp/qmc1 > /tmp/qmc2
cp /tmp/qmc2 mkspecs/unixware-g++/qmake.conf
sed 's/split -l 100/split -l 10/' configure > /tmp/q3conf
cp /tmp/q3conf configure
chmod 755 configure

echo yes | ./configure -platform unixware-g++ -shared -no-xft -no-thread -qt-gif \
    -no-sm -no-xkb -no-xcursor -no-xrandr -no-xrender -no-xinerama -no-tablet \
    -disable-opengl -disable-network > /work/q3/conf.log 2>&1
echo QT3_CONFIGURE_RC=$?

# The configure project-discovery awk step yields no projects on this guest,
# so invoke qmake directly for moc and the Qt library.
cd $QTDIR/src/moc || exit 1
../../bin/qmake moc.pro -o Makefile > /work/q3/moc-qmake.log 2>&1
gmake > /work/q3/moc-build.log 2>&1
echo QT3_MOC_RC=$?
cd $QTDIR/src || exit 1
../bin/qmake qt.pro -o Makefile > /work/q3/qt-qmake.log 2>&1
gmake > /work/q3/build.log 2>&1
echo QT3_MAKE_RC=$?
tail -15 /work/q3/build.log
df -k /
