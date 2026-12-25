#!/bin/sh
# Stage 3 guest-side KDE 1.1.2 build for UnixWare 1.0 (SVR4.2-derived).
# Builds kdesupport's libjpeg/libgif, the essential kdelibs libraries,
# and kdebase components kwm/kpanel/krootwm/kstart/kwmcom.
# Components that hit the 32 MiB guest memory wall (kfm/kfmgui, kwmmodules)
# are documented as incomplete in docs/SYSV_KDE_TRACK.md.
set -x
ulimit -f 100000
ulimit -d unlimited
PATH=/opt/gcc295/bin:/work/src/qt-1.44/bin:$PATH
export PATH
QTDIR=/work/src/qt-1.44
export QTDIR
CPPFLAGS="-I/work/kde/include"
LDFLAGS="-L/work/kde/lib"
CXXFLAGS="-D_UNIXWARE -I/usr/X/include"
export CPPFLAGS LDFLAGS CXXFLAGS

# --- kdesupport: libjpeg6a + giflib30 (needed by kdelibs/kdebase configure) ---
cd /work/src/kdesupport-1.1.2
./configure --prefix=/work/kde --with-qt-dir=$QTDIR --x-includes=/usr/X/include --x-libraries=/usr/X/lib --disable-debug > /work/kdesupport-configure.log 2>&1
cd /work/src/kdesupport-1.1.2/jpeglib6a
/opt/bin/gmake > /work/jpeg-build.log 2>&1
/opt/bin/gmake install > /work/jpeg-install.log 2>&1
cd /work/src/kdesupport-1.1.2/giflib30
/opt/bin/gmake > /work/gif-build.log 2>&1
/opt/bin/gmake install > /work/gif-install.log 2>&1

# --- kdelibs 1.1.2 ---
cd /work/src/kdelibs-1.1.2
./configure --prefix=/work/kde --with-qt-dir=$QTDIR --x-includes=/usr/X/include --x-libraries=/usr/X/lib --disable-debug > /work/kdelibs-configure.log 2>&1
# KDE 1.1.2 fakes.cpp does not include <stdlib.h> before using lrand48/srand48.
{
  echo '#include <stdlib.h>'
  cat /work/src/kdelibs-1.1.2/kdecore/fakes.cpp
} > /tmp/fakes.cpp
cp /tmp/fakes.cpp /work/src/kdelibs-1.1.2/kdecore/fakes.cpp
for d in kdecore kdeui jscript kimgio khtmlw kfmlib kfile; do
    cd /work/src/kdelibs-1.1.2/$d
    /opt/bin/gmake > /work/kdelibs-$d.log 2>&1
done
sed 's/^SUBDIRS = .*/SUBDIRS = kdecore kdeui jscript kimgio khtmlw kfmlib kfile/' \
    /work/src/kdelibs-1.1.2/Makefile > /tmp/kdel.mk
cp /tmp/kdel.mk /work/src/kdelibs-1.1.2/Makefile
/opt/bin/gmake install > /work/kdelibs-install.log 2>&1

# --- kdebase 1.1.2 (essential desktop components only) ---
cd /work/src/kdebase-1.1.2
./configure --prefix=/work/kde --with-qt-dir=$QTDIR --x-includes=/usr/X/include --x-libraries=/usr/X/lib --disable-debug --without-gl --without-pam > /work/kdebase-configure.log 2>&1
# kfm/kioslave/cgi.cpp needs setenv() prototype in old C++ headers.
{
  echo '#include <stdlib.h>'
  cat /work/src/kdebase-1.1.2/kfm/kioslave/cgi.cpp
} > /tmp/cgi.cpp
cp /tmp/cgi.cpp /work/src/kdebase-1.1.2/kfm/kioslave/cgi.cpp
for d in kwm kpanel krootwm kstart kwmcom applnk pics config; do
    cd /work/src/kdebase-1.1.2/$d
    /opt/bin/gmake > /work/kb-$d.log 2>&1
    /opt/bin/gmake install > /work/kbi-$d.log 2>&1
done

# --- Run the KDE 1.1.2 desktop components on our own X server ---
mkdir -p /work/kdehome/Desktop/Templates /work/kdehome/.kde
# Stop xdm/login if present (in a scratch guest only).
kill 176 256 179 2>/dev/null
sleep 2
DISPLAY=:0
KDEDIR=/work/kde
HOME=/work/kdehome
PATH=/work/kde/bin:/opt/gcc295/bin:/work/src/qt-1.44/bin:$PATH
LD_LIBRARY_PATH=/work/kde/lib:/work/src/qt-1.44/lib:/usr/X/lib
export DISPLAY KDEDIR HOME PATH LD_LIBRARY_PATH
/usr/X/bin/X :0 -xnetaccess on > /work/xkde.log 2>&1 &
sleep 4
kwm > /work/kwm-run.log 2>&1 &
sleep 2
kpanel > /work/kpanel-run.log 2>&1 &
sleep 2
krootwm > /work/krootwm-run.log 2>&1 &
echo "KDE 1.1.2 kwm/kpanel/krootwm launched on :0"
