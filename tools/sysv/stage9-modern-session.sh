#!/bin/sh
# Stage 9 boot-time ReUnix Desktop 1.0 Preview session for UnixWare 1.0 (AT&T SVR4.2).
# Installed as /usr/local/sbin/reunix-desktop and launched at boot from
# /etc/rc2.d/S99reunix-desktop (S69xdm stays disabled).  The stock xdm login is
# not used; the X11R5 server and the native C11/Xlib desktop start directly.
set -x
ulimit -f 100000
ulimit -d unlimited

PATH=/usr/local/bin:/opt/gcc295/bin:/opt/bin:/usr/bin:/usr/sbin:/usr/ucb:/usr/X/bin
HOME=/work/reunix-home
LD_LIBRARY_PATH=/usr/X/lib:/usr/local/lib:/usr/lib
DISPLAY=:0
export PATH HOME LD_LIBRARY_PATH DISPLAY

[ -d "$HOME" ] || mkdir "$HOME"
[ -d /work ] || mkdir /work
[ -d /work/reunix ] || mkdir /work/reunix
if [ ! -f /work/reunix/welcome.txt ]; then
    cat > /work/reunix/welcome.txt <<'EOF'
ReUnix Desktop 1.0 Preview (ReUnix Modern) on AT&T System V Release 4.2
================================================

This image boots straight into a native C11/Xlib desktop on UnixWare 1.0.
The X server is the USL XWIN WGS X11R5 server (1280x1024, 8-bit PseudoColor).
Anti-aliased text uses FreeType 2.1.10 with the original USL Type 1 fonts.

Open Applications from the panel or the dock for the full C11 suite:
Files, Editor, Calculator, Clock & Calendar, Terminal (/bin/sh on a pty),
Image Viewer, Archive Manager, Disk Usage, System Monitor, Screenshot,
Settings, Package Manager and Menu Editor.  AT&T vi and AT&T ed stay
labelled ORIGINAL.
EOF
fi
if [ ! -f /work/reunix/notes.txt ]; then
    cp /work/reunix/welcome.txt /work/reunix/notes.txt
fi

for pat in xdm dtsession olwm xfwm xfce xftree; do
    for p in $(ps -ef | grep "$pat" | grep -v grep | awk '{print $2}'); do kill "$p" 2>/dev/null; done
done
for p in $(ps -ef | grep "/usr/local/bin/reunix-desktop" | grep -v grep | awk '{print $2}'); do kill "$p" 2>/dev/null; done
for p in $(ps -ef | grep "/usr/X/bin/X" | grep -v grep | awk '{print $2}'); do kill "$p" 2>/dev/null; done
sleep 2

/usr/X/bin/X :0 -xnetaccess on </dev/null > /work/reunix-x-s9.log 2>&1 &
sleep 5
REUNIX_DESKTOP_OPEN="${REUNIX_DESKTOP_OPEN:-files,info}" /usr/local/bin/reunix-desktop </dev/null > /work/reunix-desktop-s9.log 2>&1 &
sleep 4
echo "REUNIX_MODERN_DESKTOP_READY"
ps -ef | grep "/usr/local/bin/reunix-desktop" | grep -v grep
