#!/bin/sh
# Stage 4 guest application build for UnixWare 1.0.
# Builds the remaining KDE 1.1.2 pieces on top of stage3-guest-kde.sh:
# libXau (for kdm), kspell (for kedit), kfm, kvt, kfind, kcheckpass, kdm,
# kdeutils kedit/kcalc and the KDE mimetype database.  Idempotent: anything
# already installed under /work/kde or /usr/X/lib is skipped.
set -x
ulimit -f 100000
ulimit -d unlimited
ulimit -v unlimited

TFTP_HOST=${TFTP_HOST:-192.168.1.10}
PATH=/opt/gcc295/bin:/work/src/qt-1.44/bin:/work/kde/bin:$PATH
export PATH
QTDIR=/work/src/qt-1.44
export QTDIR
CPPFLAGS="-I/work/kde/include"
LDFLAGS="-L/work/kde/lib"
CXXFLAGS="-D_UNIXWARE -I/usr/X/include"
export CPPFLAGS LDFLAGS CXXFLAGS

get_tftp() {
    f=$1
    [ -f /work/src/$f ] && return 0
    ( cd /work/src && tftp $TFTP_HOST <<EOF
binary
get $f /work/src/$f
quit
EOF
    )
}

build_install() {
    d=$1
    cd "$d" || return 1
    /opt/bin/gmake > "/work/s4-build-$(basename "$d").log" 2>&1 || { tail -10 "/work/s4-build-$(basename "$d").log"; return 1; }
    /opt/bin/gmake install >> "/work/s4-build-$(basename "$d").log" 2>&1 || return 1
    return 0
}

# --- libXau (X11R5 source; kdm links -lXau) ---
if [ ! -f /usr/X/lib/libXau.so ]; then
    get_tftp xau-r5.tar.gz
    cd /work/src || exit 1
    gzip -dc xau-r5.tar.gz | tar xf -
    cd /work/src/Xau || exit 1
    /opt/gcc295/bin/gcc -O -fPIC -I/usr/X/include -I. -c AuDispose.c AuFileName.c AuGetAddr.c AuGetBest.c AuLock.c AuRead.c AuUnlock.c AuWrite.c
    /usr/ccs/bin/ar rc libXau.a AuDispose.o AuFileName.o AuGetAddr.o AuGetBest.o AuLock.o AuRead.o AuUnlock.o AuWrite.o
    /opt/gcc295/bin/gcc -shared -Wl,-soname,libXau.so.6 -o /usr/X/lib/libXau.so.6 AuDispose.o AuFileName.o AuGetAddr.o AuGetBest.o AuLock.o AuRead.o AuUnlock.o AuWrite.o
    ln -sf libXau.so.6 /usr/X/lib/libXau.so
    cp libXau.a /usr/X/lib/
fi

# --- kspell from kdelibs (kedit links it) ---
if [ ! -f /work/kde/include/kspell.h ]; then
    if [ ! -d /work/src/kdelibs-1.1.2 ]; then
        cd /work/src || exit 1
        gzip -dc kdelibs-1.1.2.tar.gz | tar xf - 2>/dev/null
    fi
    cd /work/src/kdelibs-1.1.2 || exit 1
    if [ ! -f Makefile ]; then
        ./configure --prefix=/work/kde --with-qt-dir=$QTDIR --x-includes=/usr/X/include --x-libraries=/usr/X/lib --disable-debug > /work/kdelibs-configure-s4.log 2>&1
    fi
    if [ -f kdecore/fakes.cpp ] && ! grep -q '#include <stdlib.h>' kdecore/fakes.cpp; then
        { echo '#include <stdlib.h>'; cat kdecore/fakes.cpp; } > /tmp/fakes.cpp
        cp /tmp/fakes.cpp kdecore/fakes.cpp
    fi
    build_install /work/src/kdelibs-1.1.2/kspell || exit 1
fi

# --- KDE mimetype database (kfm reports "Could not find mime type" without it) ---
if [ ! -d /work/kde/share/mimelnk/text ]; then
    cd /work/src/kdebase-1.1.2/mimetypes || exit 1
    /opt/bin/gmake > /work/s4-mimetypes.log 2>&1
    /opt/bin/gmake install >> /work/s4-mimetypes.log 2>&1
fi

# --- kdebase components ---
build_if_missing() {
    if [ ! -x /work/kde/bin/$1 ]; then
        build_install /work/src/kdebase-1.1.2/$1 || exit 1
    fi
}
build_if_missing kfm
build_if_missing kvt
build_if_missing kfind
build_if_missing kcheckpass
build_if_missing kdm

# --- kdeutils 1.1.2 (kedit, kcalc) ---
if [ ! -x /work/kde/bin/kedit ] || [ ! -x /work/kde/bin/kcalc ]; then
    get_tftp kdeutils-1.1.2.tar.gz
    if [ ! -d /work/src/kdeutils-1.1.2 ]; then
        cd /work/src || exit 1
        gzip -dc kdeutils-1.1.2.tar.gz | tar xf - 2>/dev/null
    fi
    cd /work/src/kdeutils-1.1.2 || exit 1
    if [ ! -f Makefile ]; then
        ./configure --prefix=/work/kde --with-qt-dir=$QTDIR --x-includes=/usr/X/include --x-libraries=/usr/X/lib --disable-debug --without-gl > /work/kdeutils-configure.log 2>&1
    fi
    [ -x /work/kde/bin/kcalc ] || build_install /work/src/kdeutils-1.1.2/kcalc || exit 1
    [ -x /work/kde/bin/kedit ] || build_install /work/src/kdeutils-1.1.2/kedit || exit 1
fi

set +x
echo "Stage 4 guest applications complete"
ls -l /work/kde/bin/kfm /work/kde/bin/kvt /work/kde/bin/kfind /work/kde/bin/kdm /work/kde/bin/kedit /work/kde/bin/kcalc
