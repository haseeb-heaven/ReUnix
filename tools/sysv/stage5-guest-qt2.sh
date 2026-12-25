#!/bin/sh
# Stage 5 guest-side Qt 2.3.1 build attempt for UnixWare 1.0 (SVR4.2-derived).
# Expects /opt/gcc295 (g++ 2.95.3), /usr/X/include headers, /usr/lib/libcompat.so,
# libjpeg headers under /work/kde/include (from stage 3) and the stage5 TFTP
# payload (stage5-fetch.sh).
#
# Why this file patches Qt (all patches are guest-side only, outside the repo):
#  * The UnixWare 1.0 guest has a 64 MiB memory ceiling (about 25 MiB allocatable
#    in user space even with QEMU -m 192); g++ 2.95.3 runs out of virtual memory
#    on Qt's generated CJK codec tables and on -O2 for big widgets.  The CJK
#    codecs are stubbed and disabled with -DQT_NO_CODECS, and the library is
#    compiled with -O0.
#  * SVR4.2 declares FIONREAD in <sys/filio.h>, not <sys/ioctl.h>.
#  * SVR4.2 resolv.h does not declare res_init() without a prototype.
#  * KDE 1.1.2's jconfig.h includes <config.h>, which is not installed.
#
# Result observed on this guest: all library translation units compile, the
# final shared-library link fails with GNU ld "Memory exhausted".
set -x
ulimit -f 100000
ulimit -d unlimited

TFTP_HOST=${TFTP_HOST:-192.168.1.10}
PATH=/opt/gcc295/bin:/opt/bin:$PATH
QTDIR=/work/s5/qt-2.3.1
export PATH QTDIR
mkdir -p /work/s5

get_tftp() {
    ( cd /work/s5 && tftp $TFTP_HOST <<EOF
binary
get $1 /work/s5/$1
quit
EOF
    )
}

if [ ! -f /work/s5/qt-x11-2.3.1.tar.gz ]; then
    for p in aa ab ac; do get_tftp qt2.part.$p; done
    cat /work/s5/qt2.part.aa /work/s5/qt2.part.ab /work/s5/qt2.part.ac > /work/s5/qt-x11-2.3.1.tar.gz
fi
if [ ! -d /work/s5/qt-2.3.1 ]; then
    gzip -dc /work/s5/qt-x11-2.3.1.tar.gz | tar xf - -C /work/s5
fi

cd $QTDIR
sed -e 's|^SYSCONF_CXXFLAGS_X11.*|SYSCONF_CXXFLAGS_X11 = -I/usr/X/include|' \
    -e 's|^SYSCONF_LFLAGS_X11.*|SYSCONF_LFLAGS_X11 = -L/usr/X/lib -L/work/kde/lib|' \
    -e 's|^SYSCONF_LIBS_X11.*|SYSCONF_LIBS_X11 = -lXext -lX11 -lsocket -lnsl -lm -lcompat|' \
    -e 's|^SYSCONF_LIBS[[:space:]]*=.*|SYSCONF_LIBS = -lsocket -lnsl -lcompat -lc|' \
    -e 's|^SYSCONF_LINK[[:space:]]*=.*|SYSCONF_LINK = g++|' \
    -e 's|^SYSCONF_LINK_SHLIB[[:space:]]*=.*|SYSCONF_LINK_SHLIB = g++|' \
    configs/unixware-g++-shared > /tmp/uw2config
cp /tmp/uw2config configs/unixware-g++-shared

echo yes | ./configure -platform unixware-g++ -shared -gif -no-opengl \
    -no-thread -no-xft -system-jpeg -qt-zlib -qt-libpng -no-network \
    > /work/s5/qt2-configure.log 2>&1

for f in qbig5codec qeucjpcodec qeuckrcodec qgbkcodec qjiscodec qjpunicode \
         qrtlcodec qsjiscodec qtsciicodec; do
    echo "/* codec stubbed for 64MB-guest build */" > src/tools/$f.cpp
done
for f in src/kernel/qapplication_x11.cpp src/network/qsocketdevice_unix.cpp; do
    echo '#include <sys/filio.h>' > /tmp/hdr.cpp
    cat $f >> /tmp/hdr.cpp
    cp /tmp/hdr.cpp $f
done
awk '
NR==1134 { print "#ifndef QT_NO_CODECS" }
NR==2377 { print "#ifndef QT_NO_CODECS" }
NR==2385 { print "\t} else"; print "#endif"; print "\t{"; next }
{ print }
NR==1139 { print "#endif" }
' src/kernel/qfont_x11.cpp > /tmp/qf.cpp
cp /tmp/qf.cpp src/kernel/qfont_x11.cpp
sed 's/defined (_OS_SOLARIS_) || defined (_OS_HPUX_)/defined (_OS_SOLARIS_) || defined (_OS_HPUX_) || defined (_UNIXWARE)/' \
    src/network/qdns.cpp > /tmp/qdns.cpp
cp /tmp/qdns.cpp src/network/qdns.cpp
sed 's|#include <config.h>|/* no config.h */|' /work/kde/include/jconfig.h > /tmp/jc
cp /tmp/jc /work/kde/include/jconfig.h

gmake "SYSCONF_CXXFLAGS=-D_UNIXWARE -O0 -DQT_NO_CODECS -I/work/kde/include" sub-src \
    > /work/s5/qt2-build.log 2>&1
echo "qt2 build rc=$?"
tail -20 /work/s5/qt2-build.log
