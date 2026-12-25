#!/bin/sh
# Stage 8 boot-time Xfce 3.8.18 (GTK+ 1.2, pure C) desktop session for
# UnixWare 1.0 (AT&T SVR4.2).  Installed as /usr/local/sbin/reunix-desktop and
# run at boot from /etc/rc2.d/S99reunix-desktop instead of the stock xdm login.
set -x
ulimit -f 100000
ulimit -d unlimited

PATH=/usr/local/bin:/opt/gcc295/bin:/opt/bin:/usr/bin:/usr/sbin:/usr/ucb:/usr/X/bin
HOME=/work/xfcehome
LD_LIBRARY_PATH=/usr/X/lib:/usr/local/lib:/usr/lib
DISPLAY=:0
export PATH HOME LD_LIBRARY_PATH DISPLAY

# Stop stock login/X or a previous Xfce session so our X server owns the display.
for pat in xdm dtsession olwm xfwm xfce; do
    for p in `ps -ef | grep "$pat" | grep -v grep | awk '{print $2}'`; do kill "$p" 2>/dev/null; done
done
for p in `ps -ef | grep "/usr/X/bin/X" | grep -v grep | awk '{print $2}'`; do kill "$p" 2>/dev/null; done
sleep 2

mkdir -p "$HOME/.xfce"
/usr/X/bin/X :0 -xnetaccess on </dev/null > /work/xfce-x-s8.log 2>&1 &
sleep 5
/usr/local/bin/xfwm </dev/null > /work/xfwm-s8.log 2>&1 &
sleep 3
/usr/local/bin/xfce </dev/null > /work/xfce-s8.log 2>&1 &
sleep 4
xsetroot -solid "#2e5a88" > /work/xsetroot-s8.log 2>&1
xterm -geometry 80x22+80+70 -T "ReUnix - Xfce 3.8 (GTK 1.2)" </dev/null > /work/xterm-s8.log 2>&1 &
sleep 3
/usr/local/bin/xftree </dev/null > /work/xftree-s8.log 2>&1 &
sleep 3
echo "XFCE_SESSION_READY"
ps -ef | grep -E "xfwm|xfce|xterm|xftree|/usr/X/bin/X" | grep -v grep
