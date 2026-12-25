#!/bin/sh
# Stage 7 guest-side Qt 2.3.1 build for UnixWare 1.0 on the SVMMLIM-fixed Stage 4 guest.
#
# Stage 5 failed only at the final link ("Memory exhausted") because the SVR4.2
# kernel default 16 MiB per-process virtual-memory limit (SVMMLIM/HVMMLIM) was
# still active.  Stage 4 fixed the kernel (idtune SVMMLIM/HVMMLIM 0x7FFFFFFF,
# MAXUMEM 32768, MAXPMEM 16384, ARG_MAX 51200, idbuild -B).  On that guest Qt
# 2.3.1 configures, compiles every module and links libqt.so.2.3.1.
#
# Guest-side Qt patches (all outside the repository):
#  * nine legacy/CJK codec units are stubbed and compiled with -DQT_NO_CODECS
#    (g++ 2.95.3 runs out of real memory on the generated tables);
#  * QJpUnicodeConv (src/tools/qjpunicode.cpp) is kept/restored because
#    qfont_x11.cpp references it;
#  * SVR4.2 needs <sys/filio.h> for FIONREAD and plain prototypes for
#    strcasecmp/strncasecmp;
#  * the shared library is linked from an ar archive using GNU ar
#    (/opt/gcc295/bin/ar) to stay under the SVR4 command-line limit;
#  * uic is built at -O0 and linked with the explicit Qt/X libraries.
set -x
ulimit -f 100000
ulimit -d unlimited
ulimit -v unlimited

TFTP_HOST=${TFTP_HOST:-192.168.1.10}
PATH=/opt/gcc295/bin:/opt/bin:$PATH
QTDIR=/work/s7/qt-2.3.1
export PATH QTDIR
mkdir -p /work/s7

get_tftp() {
    ( cd /work/s7 && tftp $TFTP_HOST <<EOF
binary
get $1 /work/s7/$1
quit
EOF
    )
}

if [ ! -f /work/s7/qt-x11-2.3.1.tar.gz ]; then
    for p in aa ab ac; do get_tftp qt2.part.$p; done
    cat /work/s7/qt2.part.aa /work/s7/qt2.part.ab /work/s7/qt2.part.ac > /work/s7/qt-x11-2.3.1.tar.gz
fi
if [ ! -d "$QTDIR" ]; then
    gzip -dc /work/s7/qt-x11-2.3.1.tar.gz | tar xf - -C /work/s7
fi

cd $QTDIR || exit 1
if [ ! -f .stage7-patched ]; then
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
        > /work/s7/qt2-configure.log 2>&1

    for f in qbig5codec qeucjpcodec qeuckrcodec qgbkcodec qjiscodec qjpunicode \
             qrtlcodec qsjiscodec qtsciicodec; do
        echo "/* codec stubbed for 32-bit SVR4 guest build */" > src/tools/$f.cpp
    done
    for f in src/kernel/qapplication_x11.cpp src/network/qsocketdevice_unix.cpp; do
        if [ -f "$f" ]; then
            echo '#include <sys/filio.h>' > /tmp/hdr.cpp
            cat $f >> /tmp/hdr.cpp
            cp /tmp/hdr.cpp $f
        fi
    done
    awk '
NR==1134 { print "#ifndef QT_NO_CODECS" }
NR==2377 { print "#ifndef QT_NO_CODECS" }
NR==2385 { print "\t} else"; print "#endif"; print "\t{"; next }
{ print }
NR==1139 { print "#endif" }
' src/kernel/qfont_x11.cpp > /tmp/qf.cpp
    cp /tmp/qf.cpp src/kernel/qfont_x11.cpp
    if [ -f src/network/qdns.cpp ]; then
        sed 's/defined (_OS_SOLARIS_) || defined (_OS_HPUX_)/defined (_OS_SOLARIS_) || defined (_OS_HPUX_) || defined (_UNIXWARE)/' \
            src/network/qdns.cpp > /tmp/qdns.cpp
        cp /tmp/qdns.cpp src/network/qdns.cpp
    fi
    sed 's|#include <config.h>|/* no config.h */|' /work/kde/include/jconfig.h > /tmp/jc
    cp /tmp/jc /work/kde/include/jconfig.h
    touch .stage7-patched
fi

cat > /work/s7/proto.h <<'PEOF'
#ifdef __cplusplus
extern "C" {
#endif
int strcasecmp(const char *, const char *);
int strncasecmp(const char *, const char *, unsigned int);
#ifdef __cplusplus
}
#endif
PEOF

gmake "SYSCONF_CXXFLAGS=-D_UNIXWARE -O0 -DQT_NO_CODECS -I/work/kde/include -include /work/s7/proto.h" sub-src \
    > /work/s7/qt2-build.log 2>&1
echo "QT2_BUILD_RC=$?"
tail -15 /work/s7/qt2-build.log

if [ ! -f lib/libqt.so.2.3.1 ]; then
    echo "QT2_LINK_FROM_ARCHIVE"
    # restore the real QJpUnicodeConv source (qfont_x11.cpp and qpsprinter.cpp
    # reference it even with QT_NO_CODECS)
    mkdir -p /tmp/qjp
    ( cd /tmp/qjp && gzip -dc /work/s7/qt-x11-2.3.1.tar.gz | tar xf - qt-2.3.1/src/tools/qjpunicode.cpp )
    cp /tmp/qjp/qt-2.3.1/src/tools/qjpunicode.cpp src/tools/qjpunicode.cpp
    cd $QTDIR/src || exit 1
    CF="-c -I$QTDIR/include -I/usr/X/include -D_UNIXWARE -O0 -I/work/kde/include -fPIC"
    CF="$CF -DQT_BUILTIN_GIF_READER=1 -DQT_NO_IMAGEIO_MNG -DQT_NO_SM_SUPPORT"
    CF="$CF -I$QTDIR/src/3rdparty/zlib -I$QTDIR/src/3rdparty/libpng"
    g++ $CF -o tools/qjpunicode.o tools/qjpunicode.cpp
    rm -f /work/s7/libqt.a
    for d in kernel tools widgets dialogs iconview workspace canvas table xml 3rdparty/zlib 3rdparty/libpng; do
        for f in $d/*.o; do
            [ -f "$f" ] && ar q /work/s7/libqt.a $f
        done
    done
    cd $QTDIR || exit 1
    LF="-shared -o lib/libqt.so.2.3.1 -Wl,--whole-archive /work/s7/libqt.a"
    LF="$LF -Wl,--no-whole-archive -L/usr/X/lib -L/work/kde/lib"
    LF="$LF -lXext -lX11 -lsocket -lnsl -lm -lcompat -ljpeg"
    g++ $LF
    echo "QT2_LINK_RC=$?"
    ln -sf libqt.so.2.3.1 lib/libqt.so
fi

# uic (tools/designer/uic) is needed by KDE 2; build at -O0 and link by hand.
cd $QTDIR/tools/designer/uic || exit 1
if [ ! -f uic.o ]; then
    UF="-D_UNIXWARE -O0 -DUIC -I$QTDIR/include -I/usr/X/include -I/work/kde/include"
    UF="$UF -DQT_BUILTIN_GIF_READER=1 -DQT_NO_IMAGEIO_MNG -DQT_NO_SM_SUPPORT"
    UF="$UF -I../shared -I../util -I../../../src/3rdparty/zlib"
    g++ -c $UF -o uic.o uic.cpp
    g++ -c $UF -o ../shared/widgetdatabase.o ../shared/widgetdatabase.cpp
    g++ -c $UF -o ../shared/domtool.o ../shared/domtool.cpp
    g++ -c $UF -o ../integration/kdevelop/kdewidgets.o ../integration/kdevelop/kdewidgets.cpp
fi
if [ ! -x $QTDIR/bin/uic ]; then
    UL="-o $QTDIR/bin/uic uic.o ../shared/widgetdatabase.o ../shared/domtool.o"
    UL="$UL ../integration/kdevelop/kdewidgets.o -L$QTDIR/lib -L/usr/X/lib -L/work/kde/lib"
    UL="$UL -lqt -lXext -lX11 -lsocket -lnsl -lm -lcompat -ljpeg"
    g++ $UL
fi
ls -l lib $QTDIR/bin/uic
df -k /
