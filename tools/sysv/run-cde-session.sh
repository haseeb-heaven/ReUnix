#!/usr/bin/env bash
# Boot (if needed) the UnixWare 1.0 guest built by Stage 6 and launch the
# pure-C Xfce 3.8.18 (GTK 1.2) desktop session, then capture a screenshot.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"
UXDIR="${REUNIX_UNIXWARE_DIR:-$WORKDIR/uxdir}"
TFTP_DIR="${UNIXWARE_TFTP_DIR:-$WORKDIR/tftp}"
TELNET_PORT="${UNIXWARE_TELNET_PORT:-25333}"
MON_PORT="${UNIXWARE_MON_PORT:-4465}"
RAM_MB="${UNIXWARE_RAM:-128}"
OUT_DIR="${CDE_EVIDENCE_DIR:-$REPO_ROOT/docs/evidence/sysv-cde-eval}"
SHOT_PPM="${OUT_DIR}/unixware10-xfce38-cde-session.ppm"
SHOT_PNG="${OUT_DIR}/unixware10-xfce38-cde-session.png"

mkdir -p "$OUT_DIR" "$TFTP_DIR"
cp "$REPO_ROOT/tools/sysv/stage6-cde-session.sh" "$TFTP_DIR/cde-session.sh"

if ! nc -z 127.0.0.1 "$TELNET_PORT" >/dev/null 2>&1; then
    echo "Starting UnixWare 1.0 guest from $UXDIR ..."
    (
        cd "$REPO_ROOT"
        REUNIX_UNIXWARE_DIR="$UXDIR" \
        UNIXWARE_MON_PORT="$MON_PORT" \
        UNIXWARE_TELNET_PORT="$TELNET_PORT" \
        UNIXWARE_TFTP_DIR="$TFTP_DIR" \
        UNIXWARE_RAM="$RAM_MB" \
        nohup tools/sysv/run-unixware10.sh > /tmp/reunix-cde-qemu.log 2>&1 &
    )
    for _ in $(seq 1 120); do
        nc -z 127.0.0.1 "$TELNET_PORT" >/dev/null 2>&1 && break
        sleep 1
    done
    sleep 20
fi

python3 - "$TELNET_PORT" "$MON_PORT" "$SHOT_PPM" <<'PY'
import re, select, socket, sys, time

port, monport, shot = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
IAC, DONT, DO, WONT, WILL = 255, 254, 253, 252, 251

def clean(s, data):
    out = bytearray(); resp = bytearray(); i = 0
    while i < len(data):
        b = data[i]
        if b == IAC and i + 2 < len(data):
            cmd, opt = data[i+1], data[i+2]
            if cmd == DO: resp += bytes([IAC, WONT, opt])
            elif cmd == WILL: resp += bytes([IAC, DONT, opt])
            i += 3; continue
        out.append(b); i += 1
    if resp:
        try: s.sendall(bytes(resp))
        except Exception: pass
    return out.decode('latin1', errors='replace')

def read_until(s, pat, timeout=30):
    buf = ''; end = time.time() + timeout
    while time.time() < end:
        r, _, _ = select.select([s], [], [], 0.2)
        if r:
            try: d = s.recv(65536)
            except Exception: break
            if not d: break
            buf += clean(s, d)
            if re.search(pat, buf):
                return buf
    return buf

s = socket.create_connection(('127.0.0.1', port), timeout=10)
s.setblocking(False)
s.sendall(b'\r\n')
if 'login:' not in read_until(s, r'login:', 20):
    pass
s.sendall(b'user\r\n'); read_until(s, r'Password:', 10)
s.sendall(b'user\r\n'); time.sleep(2); read_until(s, r'[\$#] ', 5)
s.sendall(b'su -\r\n'); read_until(s, r'Password:', 10)
s.sendall(b'root\r\n'); time.sleep(2); read_until(s, r'[\$#] ', 10)
s.sendall(b"cd /tmp; (echo binary; echo 'get cde-session.sh'; echo quit) | tftp 192.168.1.10\r\n")
time.sleep(2)
s.sendall(b'sh /tmp/cde-session.sh demo\r\n')
buf = read_until(s, r'XFCE_SESSION_READY', 90)
print('session ready' if 'XFCE_SESSION_READY' in buf else 'session start failed')
time.sleep(3)

m = socket.create_connection(('127.0.0.1', monport), timeout=5)
time.sleep(0.3)
m.sendall(('screendump ' + shot + '\n').encode())
time.sleep(1)
m.sendall(b'quit\n')
s.close(); m.close()
PY

if command -v sips >/dev/null 2>&1; then
    sips -s format png "$SHOT_PPM" --out "$SHOT_PNG" >/dev/null
elif command -v convert >/dev/null 2>&1; then
    convert "$SHOT_PPM" "$SHOT_PNG"
fi
echo "Screenshot: $SHOT_PNG"
