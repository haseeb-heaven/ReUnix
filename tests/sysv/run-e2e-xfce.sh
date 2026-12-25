#!/usr/bin/env bash
# ReUnix project code; not part of original AT&T Unix.
# End-to-end verification of the pure-C Xfce 3.8.18 (GTK+ 1.2) desktop on
# AT&T UnixWare 1.0 (SVR4.2) in QEMU.
#
#   1. Boots a fresh qcow2 overlay of the out-of-tree Stage 6 Xfce image
#      (override with REUNIX_SYSV_E2E_XFCE_IMAGE), headless, on private ports.
#   2. Logs in over the guest telnet port, kills the stock xdm/X session, starts
#      X :0, xfwm 3.8.18, the Xfce panel (xfce), xftree and an xterm that proves
#      an X client can run a shell command.
#   3. Asserts the processes are running, the xterm marker file exists, and the
#      captured screendump is not blank and has left the login screen.
#
# Exit: 0 PASS, 1 FAIL, 2 BLOCKED (out-of-tree media missing).
# Env:  REUNIX_SYSV_E2E_XFCE_IMAGE, E2E_XFCE_MON_PORT (4495),
#       E2E_XFCE_TELNET_PORT (25533), E2E_EVIDENCE_DIR.
set -uo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
. "$HERE/e2e-common.sh"

MODE_LABEL="sysv-e2e-xfce"
IMAGE="${REUNIX_SYSV_E2E_XFCE_IMAGE:-$E2E_SYSV_WORKDIR/cde/uxdir/unixware10.qcow2}"
MON_PORT="${E2E_XFCE_MON_PORT:-4495}"
TELNET_PORT="${E2E_XFCE_TELNET_PORT:-25533}"
RAM_MB="${E2E_XFCE_RAM_MB:-128}"
WORK="$E2E_WORK_ROOT/xfce"
LOG="$WORK/xfce-e2e.log"
QEMU_LOG="$WORK/qemu.log"
EVIDENCE_LOG="$E2E_EVIDENCE_DIR/xfce38-e2e.txt"
EVIDENCE_PNG="$E2E_EVIDENCE_DIR/xfce38-e2e-session.png"

e2e_require_media "$IMAGE" "$MODE_LABEL"
e2e_require_free_ports "$MON_PORT" "$TELNET_PORT"

mkdir -p "$WORK" "$E2E_EVIDENCE_DIR"
e2e_log "fresh overlay of $IMAGE"
OVERLAY="$WORK/run-xfce.qcow2"
e2e_fresh_overlay "$IMAGE" "$OVERLAY"

trap e2e_stop_qemu EXIT
e2e_log "booting UnixWare 1.0 (${RAM_MB} MiB) on mon $MON_PORT telnet $TELNET_PORT"
e2e_start_qemu "$OVERLAY" "$MON_PORT" "$TELNET_PORT" "$RAM_MB" "" "$QEMU_LOG"

e2e_write_py_lib "$WORK/ux_e2e_lib.py"

python3 - "$WORK/ux_e2e_lib.py" "$MON_PORT" "$TELNET_PORT" "$WORK" "$LOG" "$EVIDENCE_PNG" <<'PY'
import os, sys

lib, mon, telnet, work, log_path, evidence_png = sys.argv[1:7]
mon = int(mon)
telnet = int(telnet)
exec(open(lib).read())

log = Log(log_path)
c = Checks(log)
g = Guest(telnet)

ok = g.login()
c.check('guest-root-login', ok, 'telnet user/user then su - root')
if not ok:
    c.summary('E2E_XFCE')
    log.close()
    sys.exit(1)
uo, _ = g.run('uname -a', 20)
c.check('guest-is-unixware-svr4.2', 'UNIX_SV' in uo and '4.2' in uo,
        ' '.join(uo.replace('\r', ' ').split())[:120])

vo, _ = g.run('xfwm -version 2>&1', 15)
c.check('xfwm-3.8-version', '3.8' in vo, ' '.join(vo.replace('\r', ' ').split())[:120])
gvo, _ = g.run('glib-config --version; gtk-config --version', 15)
c.check('gtk12-glib12-stack', '1.2.10' in gvo, 'glib/gtk 1.2.10 pure-C stack')

pre_ppm = os.path.join(work, 'xfce-pre.ppm')
ok = screendump(mon, pre_ppm, os.path.join(work, 'xfce-pre.png'))
c.check('pre-session-screendump', ok)

session_script = r'''ulimit -f 100000
ulimit -d unlimited
for p in `ps -ef | grep xdm | grep -v grep | awk '{print $2}'`; do kill -9 $p 2>/dev/null; done
for p in `ps -ef | grep dtsession | grep -v grep | awk '{print $2}'`; do kill -9 $p 2>/dev/null; done
for p in `ps -ef | grep olwm | grep -v grep | awk '{print $2}'`; do kill -9 $p 2>/dev/null; done
for p in `ps -ef | grep "/usr/X/bin/X" | grep -v grep | awk '{print $2}'`; do kill -9 $p 2>/dev/null; done
sleep 2
for p in `ps -ef | grep "/usr/X/bin/X" | grep -v grep | awk '{print $2}'`; do kill -9 $p 2>/dev/null; done
for p in `ps -ef | grep xdm | grep -v grep | awk '{print $2}'`; do kill -9 $p 2>/dev/null; done
sleep 1
trap '' HUP
PATH=/usr/local/bin:/opt/gcc295/bin:/opt/bin:/usr/bin:/usr/sbin:/usr/ucb:/usr/X/bin
export PATH
DISPLAY=:0
export DISPLAY
HOME=/work
export HOME
[ -d /work/.xfce ] || mkdir -p /work/.xfce
/usr/X/bin/X :0 -xnetaccess on > /work/e2e-x.log 2>&1 &
sleep 5
/usr/local/bin/xfwm > /work/e2e-xfwm.log 2>&1 &
sleep 3
/usr/local/bin/xfce > /work/e2e-xfce.log 2>&1 &
sleep 4
xsetroot -solid "#2e5a88" 2>/work/e2e-xsetroot.log
XR=$?
if [ $XR -ne 0 ]; then sleep 3; xsetroot -solid "#2e5a88" 2>>/work/e2e-xsetroot.log; XR=$?; fi
if [ $XR -ne 0 ]; then sleep 3; xsetroot -solid "#2e5a88" 2>>/work/e2e-xsetroot.log; XR=$?; fi
echo "XSETROOT_RC=$XR"
xterm -geometry 80x22+80+70 -T "ReUnix - Xfce 3.8 (GTK 1.2)" -e /bin/sh -c "uname -a > /work/e2e-xterm.txt; sleep 60" > /work/e2e-xterm.log 2>&1 &
sleep 3
/usr/local/bin/xftree > /work/e2e-xftree.log 2>&1 &
sleep 4
cat /work/e2e-xterm.txt
echo XFCE_SESSION_STARTED
'''
so, sok = g.sh(session_script, 120, '/tmp/e2e_xfce_session.sh')
c.check('xfce-session-script-completed', 'XFCE_SESSION_STARTED' in so and sok)
c.check('xsetroot-client-ok', 'XSETROOT_RC=0' in so)

def pids(pat):
    out, _ = g.run("ps -ef | awk '/" + pat + "/ && !/awk/ {print $2, $8}'", 15)
    return [m.group(0) for m in re.finditer(r'(?m)^\s*\d+\s+\S+', out)]

c.check('x-server-on-display-0', len(pids(r'\/usr\/X\/bin\/X')) > 0)
c.check('xfce-xfwm-running', len(pids(r'\/usr\/local\/bin\/xfwm')) > 0)
c.check('xfce-panel-running', len(pids(r'\/usr\/local\/bin\/xfce')) > 0)
c.check('xfce-xftree-running', len(pids(r'\/usr\/local\/bin\/xftree')) > 0)
c.check('xfce-xterm-running', len(pids(r'xterm -geometry')) > 0)

xo, _ = g.run('cat /work/e2e-xterm.txt', 15)
c.check('x-client-ran-shell-inside-guest', 'UNIX_SV' in xo and '4.2' in xo,
        'xterm launched /bin/sh and wrote uname -a to /work/e2e-xterm.txt')

time.sleep(2)
final_ppm = os.path.join(work, 'xfce-session.ppm')
ok = screendump(mon, final_ppm, evidence_png)
c.check('session-screendump', ok)
st = ppm_stats(final_ppm) if ok else {'nonblack': 0, 'colors': 0, 'w': 0, 'h': 0, 'mean': 0}
d_pre = ppm_diff(pre_ppm, final_ppm) if ok else 0.0
c.check('screen-not-blank', st['nonblack'] >= 0.05 and st['colors'] >= 12,
        'size=%dx%d nonblack=%.3f colors=%d' % (st['w'], st['h'], st['nonblack'], st['colors']))
c.check('screen-left-login-screen', d_pre >= 0.03, 'changed=%.3f of pixels vs pre-session' % d_pre)

ok = c.summary('E2E_XFCE')
g.close()
log.close()
sys.exit(0 if ok else 1)
PY
RC=$?

if [ -f "$LOG" ]; then
    cp "$LOG" "$EVIDENCE_LOG"
    echo "--- raw guest log ($EVIDENCE_LOG) ---"
    cat "$LOG"
fi
if [ "$RC" -ne 0 ]; then
    echo "E2E_XFCE_RESULT=FAIL"
    exit 1
fi
echo "E2E_XFCE_RESULT=PASS"
exit 0
