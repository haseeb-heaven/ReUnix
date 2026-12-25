#!/bin/sh
# Stage 6 guest-side desktop session on UnixWare 1.0:
# X11R5 + Xfwm 3.8.18 + Xfce 3.8.18 panel (GTK+ 1.2.10, pure C).
# Usage: stage6-cde-session.sh [demo]   ("demo" opens xterm + xftree)
set -x

ulimit -f 100000
ulimit -d unlimited
PATH=/usr/local/bin:/opt/gcc295/bin:/opt/bin:/usr/bin:/usr/sbin:/usr/ucb:/usr/X/bin
export PATH
DISPLAY=:0
export DISPLAY

# Stop the stock UnixWare login/X so our X server owns the display.
for pat in xdm dtsession olwm; do
    for p in `ps -ef | grep "$pat" | grep -v grep | awk '{print $2}'`; do kill "$p" 2>/dev/null; done
done
for p in `ps -ef | grep "/usr/X/bin/X" | grep -v grep | awk '{print $2}'`; do kill "$p" 2>/dev/null; done
sleep 2

/usr/X/bin/X :0 -xnetaccess on > /work/xfce-x.log 2>&1 &
sleep 5

[ -d "$HOME/.xfce" ] || mkdir -p "$HOME/.xfce"
/usr/local/bin/xfwm > /work/xfwm.log 2>&1 &
sleep 3
/usr/local/bin/xfce > /work/xfce.log 2>&1 &
sleep 4

if [ "$1" = "demo" ]; then
    xsetroot -solid "#2e5a88" 2>/work/xsetroot.log
    xterm -geometry 80x22+80+70 -T "ReUnix - Xfce 3.8 (GTK 1.2)" > /work/xterm.log 2>&1 &
    sleep 3
    /usr/local/bin/xftree > /work/xftree.log 2>&1 &
    sleep 4
fi

echo "XFCE_SESSION_READY"
ps -ef | grep -E "xfwm|xfce|xterm|xftree|/usr/X/bin/X" | grep -v grep
