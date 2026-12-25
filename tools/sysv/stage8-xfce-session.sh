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

# Session lock and logout helpers using the original UnixWare hooks
# (/usr/X/bin/xlock with /etc/shadow auth, /usr/X/bin/xdm for the login prompt).
cat > /usr/local/bin/reunix-lock <<'EOF'
#!/bin/sh
# ORIGINAL X11R5 xlock shipped with AT&T System V Release 4.2 (UnixWare 1.0).
DISPLAY=:0 exec /usr/X/bin/xlock "$@"
EOF
cat > /usr/local/bin/reunix-logout <<'EOF'
#!/bin/sh
# End the Xfce 3.8 session and hand display :0 to the AT&T System V xdm login prompt.
for p in `ps -ef | awk '$8 == "xfwm" || $8 == "xfce" || $8 == "xftree" || $8 == "xterm" {print $2}'`; do
    kill $p 2>/dev/null
done
sleep 1
if ! ps -ef | grep xdm | grep -v grep >/dev/null 2>&1; then
    /usr/X/bin/xdm > /work/xdm-logout.log 2>&1 &
fi
EOF
chmod 755 /usr/local/bin/reunix-lock /usr/local/bin/reunix-logout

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
