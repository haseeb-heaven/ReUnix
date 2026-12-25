#!/bin/sh
# Stage 6 guest-side build for the pure-C desktop track:
#   glib 1.2.10 + GTK+ 1.2.10 + libXpm 3.5.10 + Xfce 3.8.18 on AT&T UnixWare 1.0 (SVR4.2).
# Requires the Stage 3 toolchain (/opt/gcc295 gcc 2.95.3, /opt/bin/gmake, X11 headers, libcompat).
# Source tarballs and stage6-compat6.c are fetched from the host TFTP root (192.168.1.10).
set -x

ulimit -f 100000
ulimit -d unlimited
PATH=/usr/local/bin:/opt/gcc295/bin:/opt/bin:/usr/bin:/usr/sbin:/usr/ucb:/usr/X/bin
export PATH
TFTP_HOST=${TFTP_HOST:-192.168.1.10}
LIBS="-lsocket -lnsl"
export LIBS

WORK=/work/cde
mkdir -p "$WORK" /usr/local
cd "$WORK" || exit 1

fetch() {
    ( echo binary; echo "get $1"; echo quit ) | tftp "$TFTP_HOST"
}

for f in glib-1.2.10.tar.gz "gtk+-1.2.10.tar.gz" libXpm-3.5.10.tar.gz xfce-3.8.18.tar.gz compat6.c; do
    [ -f "$WORK/$f" ] || fetch "$f"
done

gzip -dc glib-1.2.10.tar.gz | tar xf -
gzip -dc "gtk+-1.2.10.tar.gz" | tar xf -
gzip -dc libXpm-3.5.10.tar.gz | tar xf -
gzip -dc xfce-3.8.18.tar.gz | tar xf -

# libtool 1.3.4 re-execs itself with an empty ORIGINAL_CONFIG_SHELL when the shell's
# echo test fails on UnixWare; default that fallback to /bin/sh so configure can proceed.
for d in glib-1.2.10 "gtk+-1.2.10" xfce-3.8.18; do
    if [ -f "$d/ltconfig" ]; then
        sed 's|exec "${ORIGINAL_CONFIG_SHELL}"|exec "${ORIGINAL_CONFIG_SHELL-/bin/sh}"|' "$d/ltconfig" > /tmp/lt.new
        mv /tmp/lt.new "$d/ltconfig"
        chmod 775 "$d/ltconfig"
    fi
done

# --- glib 1.2.10 (GTK 1.2 needs no thread implementation) ---
cd "$WORK/glib-1.2.10" || exit 1
./configure --prefix=/usr/local --with-threads=none --disable-static > "$WORK/glib-conf.log" 2>&1 || exit 1
gmake > "$WORK/glib-make.log" 2>&1 || exit 1
gmake install > "$WORK/glib-install.log" 2>&1 || exit 1

# --- GTK+ 1.2.10 (static libtool build; X11R5 libs need -lsocket -lnsl) ---
cd "$WORK/gtk+-1.2.10" || exit 1
./configure --prefix=/usr/local --with-x --x-includes=/usr/X/include --x-libraries=/usr/X/lib \
    --disable-static > "$WORK/gtk-conf.log" 2>&1 || exit 1
gmake > "$WORK/gtk-make.log" 2>&1 || exit 1
gmake install > "$WORK/gtk-install.log" 2>&1 || exit 1

# --- libXpm 3.5.10 (Xfce 3.8 needs XpmReadFileToXpmImage, missing from Xpm 3.0c) ---
cd "$WORK/libXpm-3.5.10" || exit 1
XPM_CFLAGS="-I/usr/X/include"
XPM_LIBS="-L/usr/X/lib -lX11"
export XPM_CFLAGS XPM_LIBS
./configure --prefix=/usr/X --x-includes=/usr/X/include --x-libraries=/usr/X/lib \
    > "$WORK/xpm-conf.log" 2>&1 || exit 1
gmake > "$WORK/xpm-make.log" 2>&1 || exit 1
gmake install > "$WORK/xpm-install.log" 2>&1 || exit 1
# libtool on SVR4.2 emits a static archive only; point -lXpm at it.
cd /usr/X/lib || exit 1
rm -f libXpm.so libXpm.so.4
ln -s libXpm.a libXpm.so
ln -s libXpm.a libXpm.so.4

# --- SVR4.2 libc gap shims (setitimer/getitimer/getdtablesize/glob/environ) ---
cd "$WORK" || exit 1
/opt/gcc295/bin/gcc -O -fPIC -Wall -c compat6.c -o compat6.o || exit 1
/opt/gcc295/bin/gcc -shared -Wl,-soname,libcompat.so -o /usr/lib/libcompat.so.new \
    /work/compat/compat.o compat6.o || exit 1
cp /usr/lib/libcompat.so.new /usr/lib/libcompat.so
rm -f /usr/lib/libcompat.so.new

# --- Xfce 3.8.18 ---
cd "$WORK/xfce-3.8.18" || exit 1
./configure --prefix=/usr/local --x-includes=/usr/X/include --x-libraries=/usr/X/lib \
    > "$WORK/xfce-conf.log" 2>&1 || exit 1
gmake > "$WORK/xfce-make.log" 2>&1 || exit 1
for d in xfwm xfce xftree xfpager; do
    gmake -C "$d" install > "$WORK/xfce-install-$d.log" 2>&1 || exit 1
done
for d in xfce_theme xfce xfwm xfmenu xfrun xfglob other backdrops icons palettes textures sounds fonts cursors scripts; do
    if [ -f "$d/Makefile" ]; then
        gmake -C "$d" install-data > "/tmp/id-$d.log" 2>&1 || echo "data install failed: $d"
    fi
done
echo STAGE6_CDE_BUILD_OK
