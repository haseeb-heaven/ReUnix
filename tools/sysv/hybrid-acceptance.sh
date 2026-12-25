#!/usr/bin/env bash
# ReUnix HYBRID acceptance test (System V + KDE track).
# Drives a running UnixWare 1.0 QEMU guest (or boots one if the telnet port is
# closed): opens the HYBRID ReUnix Editor, which invokes the real AT&T System V
# /usr/bin/ed, edits and saves a file, then verifies the file changed on disk.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"
UXDIR="${REUNIX_UNIXWARE_DIR:-$WORKDIR/hybrid}"
TELNET_PORT="${UNIXWARE_TELNET_PORT:-25223}"
MON_PORT="${UNIXWARE_MON_PORT:-4447}"
TFTP_DIR="${UNIXWARE_TFTP_DIR:-$UXDIR/tftp}"
OUT_DIR="${HYBRID_EVIDENCE_DIR:-$REPO_ROOT/docs/evidence/sysv-kde-eval}"
SHOT="${OUT_DIR}/hybrid-acceptance-editor.ppm"

mkdir -p "$OUT_DIR"

if ! nc -z 127.0.0.1 "$TELNET_PORT" >/dev/null 2>&1; then
    echo "Starting UnixWare 1.0 QEMU guest from $UXDIR ..."
    (
        cd "$REPO_ROOT"
        REUNIX_UNIXWARE_DIR="$UXDIR" \
        UNIXWARE_MON_PORT="$MON_PORT" \
        UNIXWARE_TELNET_PORT="$TELNET_PORT" \
        UNIXWARE_TFTP_DIR="$TFTP_DIR" \
        UNIXWARE_RAM="${UNIXWARE_RAM:-64}" \
        nohup tools/sysv/run-unixware10.sh > /tmp/reunix-hybrid-qemu.log 2>&1 &
    )
    for i in $(seq 1 120); do
        if nc -z 127.0.0.1 "$TELNET_PORT" >/dev/null 2>&1; then break; fi
        sleep 1
    done
    sleep 20
fi

python3 - "$TELNET_PORT" "$MON_PORT" "$SHOT" <<'PY'
import socket, sys, time, select, re

port, monport, shot = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
IAC, DONT, DO, WONT, WILL = 255, 254, 253, 252, 251

def clean_recv(s, timeout=1.0):
    buf = b''
    end = time.time() + timeout
    while time.time() < end:
        r, _, _ = select.select([s], [], [], 0.2)
        if not r:
            continue
        try:
            d = s.recv(4096)
        except Exception:
            break
        if not d:
            break
        buf += d
    out = bytearray(); resp = bytearray(); i = 0
    while i < len(buf):
        b = buf[i]
        if b == IAC and i + 2 < len(buf):
            cmd = buf[i+1]; opt = buf[i+2]
            if cmd == DO: resp += bytes([IAC, WONT, opt])
            elif cmd == WILL: resp += bytes([IAC, DONT, opt])
            i += 3; continue
        out.append(b); i += 1
    if resp:
        s.sendall(bytes(resp))
    return out.decode('latin1', errors='replace')

def until(s, token, timeout=20):
    out = ''
    end = time.time() + timeout
    while time.time() < end:
        out += clean_recv(s, 0.5)
        if token in out:
            return out
    return out

def login():
    s = socket.create_connection(('127.0.0.1', port), timeout=5)
    s.setblocking(False)
    until(s, 'login:', 15)
    s.sendall(b'\r\n')
    until(s, 'login:', 5)
    s.sendall(b'user\r\n')
    until(s, 'Password:', 5)
    s.sendall(b'user\r\n')
    until(s, '(y/n)?', 5)
    s.sendall(b'n\r\n')
    until(s, '$ ', 5)
    s.sendall(b'su -\r\n')
    until(s, 'Password:', 5)
    s.sendall(b'root\r\n')
    until(s, '(y/n)?', 5)
    s.sendall(b'n\r\n')
    until(s, '# ', 5)
    return s

def run_guest(script, timeout=120, name='/tmp/hybrid_accept.sh'):
    s = login()
    payload = "cat > %s << 'XEOF'\r\n" % name + script.replace('\n', '\r\n') + "\r\nXEOF\r\n"
    s.sendall(payload.encode())
    time.sleep(0.4)
    clean_recv(s, 1.0)
    s.sendall(("sh %s; echo __RC=$?__\r\n" % name).encode())
    out = ''
    end = time.time() + timeout
    while time.time() < end:
        out += clean_recv(s, 1.0)
        if '__RC=' in out:
            out += clean_recv(s, 1.5)
            break
    s.close()
    return out

setup_script = r'''
cd /work/reunix
KWMPID=`ps -ef | /usr/bin/awk '/\/work\/kde\/bin\/kwm/ {print $2}'`
if [ -n "$KWMPID" ]; then
    echo "KDE_ALREADY_RUNNING"
else
    for p in `ps -ef | /usr/bin/awk '/usr\/X\/bin\/xdm|\/usr\/X\/bin\/X / {print $2}'`; do kill $p 2>/dev/null; done
    sleep 2
    trap '' HUP
    DISPLAY=:0
    KDEDIR=/work/kde
    HOME=/work/kdehome
    PATH=/work/kde/bin:/work/reunix/bin:/opt/gcc295/bin:/work/src/qt-1.44/bin:$PATH
    LD_LIBRARY_PATH=/work/kde/lib:/work/src/qt-1.44/lib:/usr/X/lib
    export DISPLAY KDEDIR HOME PATH LD_LIBRARY_PATH
    mkdir -p /work/kdehome/Desktop /work/kdehome/.kde
    /usr/X/bin/X :0 -xnetaccess on > /work/x-hybrid.log 2>&1 &
    sleep 5
    /work/kde/bin/kwm > /work/kwm-hybrid.log 2>&1 &
    sleep 2
    /work/kde/bin/kpanel > /work/kpanel-hybrid.log 2>&1 &
    sleep 2
    /work/kde/bin/krootwm > /work/krootwm-hybrid.log 2>&1 &
    sleep 2
    echo "KDE_STARTED"
fi
printf 'original AT&T System V note line one\nsecond original line\n' > /work/reunix/acceptance.txt
echo "BEFORE_FILE:"
cat /work/reunix/acceptance.txt
echo "ED_TOOL:"
ls -l /usr/bin/ed
DISPLAY=:0
KDEDIR=/work/kde
HOME=/work/kdehome
PATH=/work/kde/bin:/work/reunix/bin:/opt/gcc295/bin:/work/src/qt-1.44/bin:$PATH
LD_LIBRARY_PATH=/work/kde/lib:/work/src/qt-1.44/lib:/usr/X/lib
export DISPLAY KDEDIR HOME PATH LD_LIBRARY_PATH
trap '' HUP
/work/reunix/bin/reunix-ed /work/reunix/acceptance.txt --auto-edit "HYBRID_ACCEPTANCE: edited through original /usr/bin/ed" --auto-exit 9000 > /work/reunix/reunix-ed.log 2>&1 &
sleep 2
echo "LAUNCHED_HYBRID_EDITOR"
'''

print(run_guest(setup_script, timeout=90).replace('\r', ''))

# Capture the running HYBRID editor window from the QEMU monitor.
time.sleep(1.5)
ms = socket.create_connection(('127.0.0.1', monport), timeout=5)
ms.recv(4096)
ms.sendall(("screendump %s\n" % shot).encode())
time.sleep(0.5)
ms.close()

time.sleep(8)

verify_script = r'''
echo "AFTER_FILE:"
cat /work/reunix/acceptance.txt
echo "AFTER_SIZE:"
ls -l /work/reunix/acceptance.txt
if grep 'HYBRID_ACCEPTANCE: edited through original /usr/bin/ed' /work/reunix/acceptance.txt > /dev/null; then
    echo "VERIFY_MARKER=PRESENT"
else
    echo "VERIFY_MARKER=MISSING"
fi
if grep 'original AT&T System V note line one' /work/reunix/acceptance.txt > /dev/null; then
    echo "VERIFY_ORIGINAL_LINE=RETAINED"
else
    echo "VERIFY_ORIGINAL_LINE=LOST"
fi
'''
out = run_guest(verify_script, timeout=40).replace('\r', '')
print(out)
ok = ('VERIFY_MARKER=PRESENT' in out) and ('VERIFY_ORIGINAL_LINE=RETAINED' in out)
print('HYBRID_ACCEPTANCE_RESULT=' + ('PASS' if ok else 'FAIL'))
sys.exit(0 if ok else 1)
PY
