#!/bin/sh
# ReUnix hybrid application build for UnixWare 1.0 (SVR4.2) inside QEMU.
# Expects the C11 sources from tools/sysv/hybrid/ in /work/reunix/src and the
# Stage 3 KDE 1.1.2 installation under /work/src and /work/kde.
# The ReUnix wrappers are pure C11 built with gcc 2.95.3 against plain Xlib;
# upstream KDE 1.1.2 / Qt 1.44 (kvt) remains third-party C++ built with g++.
set -x
ulimit -f 100000
ulimit -d unlimited
PATH=/opt/gcc295/bin:/work/src/qt-1.44/bin:$PATH
export PATH
QTDIR=/work/src/qt-1.44
export QTDIR

mkdir -p /work/reunix/bin /work/reunix/src
cd /work/reunix/src

CC=/opt/gcc295/bin/gcc
CFLAGS="-O2 -D_UNIXWARE -I/work/reunix/src -I/usr/X/include"
XLD="-L/usr/X/lib -lX11 -lsocket -lnsl -lcompat"

$CC $CFLAGS -o /work/reunix/bin/reunix-ed reunix-ed.c $XLD
$CC $CFLAGS -o /work/reunix/bin/reunix-fm reunix-fm.c $XLD
$CC $CFLAGS -o /work/reunix/bin/reunix-apps reunix-apps.c $XLD

# kvt (KDE 1.1.2 terminal) built from kdebase-1.1.2. Patch its Help/About text
# so the HYBRID terminal names the KDE layer and the original AT&T System V sh.
if [ -f /work/src/kdebase-1.1.2/kvt/main.C ]; then
    cd /work/src/kdebase-1.1.2/kvt
    if grep 'extern "C" int seteuid' main.C > /dev/null; then
        :
    else
        /usr/bin/ed main.C <<'ZZEOF'
1i
extern "C" int seteuid(unsigned int);
.
w
q
ZZEOF
    fi
    if grep 'ReUnix HYBRID Terminal' main.C > /dev/null; then
        :
    else
        /usr/bin/ed main.C <<'ZZEOF'
/QString at = KVT_VERSION;/
a
    at += i18n("\n\nReUnix HYBRID Terminal\nModern layer: KDE 1.1.2 kvt terminal emulator (Qt 1.44)\nOriginal tool: AT&T UNIX System V /bin/sh (sh.sl 1.1 1.0, 10/31/92)\n");
.
w
q
ZZEOF
    fi
    /opt/bin/gmake > /work/kvt-build.log 2>&1
    cd /work/reunix/src
fi
if [ -x /work/src/kdebase-1.1.2/kvt/kvt ]; then
    cp /work/src/kdebase-1.1.2/kvt/kvt /work/reunix/bin/kvt
fi

# Launcher scripts and KDE panel/rootwm menu entries.
for f in reunix-editor.sh reunix-files.sh reunix-term.sh reunix-orig-ed.sh reunix-orig-vi.sh reunix-orig-sh.sh; do
    cp launchers/$f /work/reunix/bin/$f
    chmod +x /work/reunix/bin/$f
done

mkdir -p /work/kde/share/applnk/ReUnix
for f in desktop/*.kdelnk; do
    cat $f > /work/kde/share/applnk/ReUnix/`basename $f`
done
cat desktop/ReUnix.directory > /work/kde/share/applnk/ReUnix/.directory

# Make sure the ReUnix menu folder appears in the top-level KDE menu order.
if [ -f /work/kde/share/applnk/.directory ]; then
    cp /work/kde/share/applnk/.directory.orig /tmp/toporig 2>/dev/null || cp /work/kde/share/applnk/.directory /work/kde/share/applnk/.directory.orig
    cp /work/kde/share/applnk/.directory.orig /work/kde/share/applnk/.directory
    if grep 'ReUnix' /work/kde/share/applnk/.directory > /dev/null; then
        :
    else
        sed 's/^SortOrder=.*/&,ReUnix/' /work/kde/share/applnk/.directory > /tmp/topdir
        cp /tmp/topdir /work/kde/share/applnk/.directory
    fi
fi

ls -l /work/reunix/bin
ls -l /work/kde/share/applnk/ReUnix
echo "HYBRID_BUILD_OK"
