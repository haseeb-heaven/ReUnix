#!/bin/sh
# Stage 5 guest-side Qt 3.3.8 attempt for UnixWare 1.0 (SVR4.2-derived).
# Expects /opt/gcc295 (g++ 2.95.3), /usr/X/include headers and the stage5 TFTP
# payload (stage5-fetch.sh).
#
# Result observed on this guest: configure starts and accepts the Qt Open
# Source Edition licence, then building qmake aborts with
# "generators/unix/unixmake2.cpp:990: virtual memory exhausted" in the 64 MiB
# guest.  KDE 3.5 was therefore not attempted.
set -x
ulimit -f 100000
ulimit -d unlimited

TFTP_HOST=${TFTP_HOST:-192.168.1.10}
PATH=/opt/gcc295/bin:/opt/bin:$PATH
QTDIR=/work/q3/qt-x11-free-3.3.8
export PATH QTDIR
mkdir -p /work/q3

get_tftp() {
    ( cd /work/q3 && tftp $TFTP_HOST <<EOF
binary
get $1 /work/q3/$1
quit
EOF
    )
}

if [ ! -f /work/q3/qt3.tar.gz ]; then
    for p in aa ab ac ad ae af; do get_tftp qt3.part.$p; done
    cat /work/q3/qt3.part.a? > /work/q3/qt3.tar.gz
fi
if [ ! -d "$QTDIR" ]; then
    gzip -dc /work/q3/qt3.tar.gz | tar xf - -C /work/q3
fi

cd $QTDIR
echo yes | ./configure -platform unixware-g++ -shared -no-xft -no-thread -qt-gif \
    -no-sm -no-xkb -no-xcursor -no-xrandr -no-xrender -no-xinerama -no-tablet \
    -disable-opengl -disable-network > /work/q3/conf.log 2>&1
echo "qt3 configure rc=$?"
tail -25 /work/q3/conf.log
