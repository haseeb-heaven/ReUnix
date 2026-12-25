#!/bin/sh
# Stage 4 KDE 1.1.2 desktop session for UnixWare 1.0.
# Creates hybrid-labelled desktop entries, starts the X server on :0 and
# launches kwm, kpanel, kfm, krootwm, kvt (AT&T Bourne shell), kedit and
# kcalc.  The caller must keep its console/telnet connection open while the
# screenshot is taken, otherwise UnixWare sends SIGHUP to the foreground
# session (the guest has no nohup/setsid in the base image).
set -x
ulimit -f 100000

KDEDIR=/work/kde
HOME=/work/kdehome
PATH=/work/kde/bin:/opt/gcc295/bin:/work/src/qt-1.44/bin:/usr/X/bin:$PATH
LD_LIBRARY_PATH=/work/kde/lib:/work/src/qt-1.44/lib:/usr/X/lib
DISPLAY=:0
export KDEDIR HOME PATH LD_LIBRARY_PATH DISPLAY

mkdir -p /work/kdehome/Desktop /work/kdehome/.kde /work/kdehome/.kfm

mkentry() {
    fn=$1; exe=$2; nm=$3; cmt=$4
    cat > /work/kdehome/Desktop/$fn <<EOF
# KDE Config File
[KDE Desktop Entry]
BinaryPattern=$exe;
Protocols=file;
Exec=$exe
Icon=exec.xpm
MiniIcon=exec.xpm
Type=Application
Terminal=0
Comment=$cmt
Name=$nm
EOF
}
mkentry MODERN-kedit.kdelnk kedit "MODERN kedit" "MODERN KDE 1.1.2 editor"
mkentry MODERN-kcalc.kdelnk kcalc "MODERN kcalc" "MODERN KDE 1.1.2 calculator"
mkentry MODERN-kfind.kdelnk kfind "MODERN kfind" "MODERN KDE 1.1.2 file finder"
mkentry HYBRID-kvt.kdelnk kvt "HYBRID kvt terminal" "HYBRID KDE terminal running AT and T Unix sh"
mkentry ORIGINAL-ATandT-xterm.kdelnk xterm "ORIGINAL AT and T xterm" "ORIGINAL AT and T Unix X11R5 terminal"

cat > /work/kdehome/Desktop/WELCOME.txt << 'EOF'
ReUnix - AT&T System V + real KDE 1.1.2 (stage 4)
====================================================
OS base: AT&T UnixWare 1.0 (SVR4.2-derived), i386, QEMU 96 MB
Desktop: KDE 1.1.2 (kwm, kpanel, kfm, krootwm, kvt, kedit, kcalc, kfind)
Apps labelled ORIGINAL (AT&T Unix), MODERN (KDE), HYBRID (KDE + AT&T tool).
EOF

# stop any previous KDE/X session on :0
for p in `ps -ef | awk '$8 == "kwm" || $8 == "kpanel" || $8 == "krootwm" || $8 == "kfm" || $8 == "kvt" || $8 == "kedit" || $8 == "kcalc" || $8 == "/usr/X/bin/X" || $8 == "/usr/X/bin/xdm" || $8 == "xdm" {print $2}'`; do
    kill -9 $p 2>/dev/null
done
sleep 1

/usr/X/bin/X :0 -xnetaccess on > /work/x-s4.log 2>&1 &
sleep 4
kfm > /work/kfm-s4.log 2>&1 &
sleep 1
krootwm > /work/krootwm-s4.log 2>&1 &
sleep 1
kpanel > /work/kpanel-s4.log 2>&1 &
sleep 1
kwm > /work/kwm-s4.log 2>&1 &
sleep 4
kvt -e /bin/sh -c "uname -a; echo ReUnix on AT and T UnixWare 1.0 with KDE 1.1.2; echo HYBRID kvt running the AT and T Bourne shell; sleep 600" > /work/kvt-s4.log 2>&1 &
sleep 1
kedit /work/kdehome/Desktop/WELCOME.txt > /work/kedit-s4.log 2>&1 &
sleep 1
kcalc > /work/kcalc-s4.log 2>&1 &
sleep 1
kfm /work/kdehome/Desktop > /work/kfmwin-s4.log 2>&1 &
sleep 1
echo SESSION_STARTED
