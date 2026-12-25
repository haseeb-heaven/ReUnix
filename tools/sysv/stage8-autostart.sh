#!/usr/bin/env bash
# Stage 8: install boot-time desktop autostart into a UnixWare 1.0 guest,
# reboot it headless and verify the desktop appears without the stock xdm
# login dialog.
#
#   tools/sysv/stage8-autostart.sh kde     # KDE 1.1.2 image
#   tools/sysv/stage8-autostart.sh xfce    # Xfce 3.8.18 (GTK+ 1.2) image
#
# Env overrides: REUNIX_UNIXWARE_DIR, UNIXWARE_MON_PORT, UNIXWARE_TELNET_PORT,
# UNIXWARE_TFTP_DIR, UNIXWARE_RAM, KEEP_QEMU=1, AUTOSTART_SKIP_REBOOT=1.
set -euo pipefail

MODE="${1:-kde}"
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"

case "$MODE" in
    kde)
        UXDIR="${REUNIX_UNIXWARE_DIR:-$WORKDIR/unixware10/unixware10x86-lemu}"
        MON_PORT="${UNIXWARE_MON_PORT:-4445}"
        TELNET_PORT="${UNIXWARE_TELNET_PORT:-25023}"
        TFTP_DIR="${UNIXWARE_TFTP_DIR:-$WORKDIR/tftproot}"
        RAM_MB="${UNIXWARE_RAM:-96}"
        OUT_DIR="${KDE_EVIDENCE_DIR:-$REPO/docs/evidence/sysv-kde-eval}"
        SHOT_PNG="$OUT_DIR/unixware10-kde112-stage8-autostart.png"
        SESSION="stage8-kde-session.sh"
        ;;
    xfce)
        UXDIR="${REUNIX_UNIXWARE_DIR:-$WORKDIR/cde/uxdir}"
        MON_PORT="${UNIXWARE_MON_PORT:-4465}"
        TELNET_PORT="${UNIXWARE_TELNET_PORT:-25333}"
        TFTP_DIR="${UNIXWARE_TFTP_DIR:-$WORKDIR/tftp}"
        RAM_MB="${UNIXWARE_RAM:-128}"
        OUT_DIR="${CDE_EVIDENCE_DIR:-$REPO/docs/evidence/sysv-cde-eval}"
        SHOT_PNG="$OUT_DIR/unixware10-xfce38-stage8-autostart.png"
        SESSION="stage8-xfce-session.sh"
        ;;
    *) echo "usage: $0 kde|xfce" >&2; exit 2 ;;
esac

SHOT_PPM="${SHOT_PNG%.png}.ppm"
mkdir -p "$TFTP_DIR" "$OUT_DIR" "$REPO/docs/evidence"
cp "$HERE/$SESSION" "$TFTP_DIR/$SESSION"
cp "$HERE/stage8-guest-autostart.sh" "$TFTP_DIR/stage8-guest-autostart.sh"
cp "$HERE/stage8-kde-session.sh" "$TFTP_DIR/stage8-kde-session.sh"
cp "$HERE/stage8-xfce-session.sh" "$TFTP_DIR/stage8-xfce-session.sh"

if ! nc -z 127.0.0.1 "$TELNET_PORT" >/dev/null 2>&1; then
    echo "[stage8] booting UnixWare 1.0 ($MODE) from $UXDIR"
    (
        cd "$REPO"
        REUNIX_UNIXWARE_DIR="$UXDIR" \
        UNIXWARE_MON_PORT="$MON_PORT" \
        UNIXWARE_TELNET_PORT="$TELNET_PORT" \
        UNIXWARE_TFTP_DIR="$TFTP_DIR" \
        UNIXWARE_RAM="$RAM_MB" \
        nohup tools/sysv/run-unixware10.sh -display none > "/tmp/reunix-stage8-$MODE-qemu.log" 2>&1 &
    )
    sleep 2
    for _ in $(seq 1 120); do
        nc -z 127.0.0.1 "$TELNET_PORT" >/dev/null 2>&1 && break
        sleep 1
    done
fi

python3 - "$TELNET_PORT" "$MON_PORT" "$SHOT_PPM" "$MODE" "${AUTOSTART_SKIP_REBOOT:-0}" <<'PY'
import re, select, socket, sys, time

port, monport, shot = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
mode = sys.argv[4]
skip_reboot = sys.argv[5] == '1'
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

def run_guest_cmd(s, cmd, token, timeout=60):
    s.sendall((cmd + '\r\n').encode())
    return read_until(s, token, timeout)

def mon(cmd, wait=1.5):
    m = socket.create_connection(('127.0.0.1', monport), timeout=5)
    time.sleep(0.3)
    m.sendall((cmd + '\n').encode())
    time.sleep(wait)
    m.close()

# 1. log in as root over the guest telnet port (retry until the guest is at
# its login prompt; QEMU's hostfwd accepts connections before telnetd runs).
def root_login():
    for _ in range(12):
        try:
            s = socket.create_connection(('127.0.0.1', port), timeout=10)
            s.setblocking(False)
            s.sendall(b'\r\n')
            if re.search(r'login:', read_until(s, r'login:', 40)):
                s.sendall(b'user\r\n'); read_until(s, r'Password:', 15)
                s.sendall(b'user\r\n'); time.sleep(2)
                d = read_until(s, r'Display Desktop', 6)
                if 'Display Desktop' in d:
                    s.sendall(b'n\r\n')
                read_until(s, r'[\$#] ', 8)
                s.sendall(b'su -\r\n'); read_until(s, r'Password:', 15)
                s.sendall(b'root\r\n'); time.sleep(2)
                d = read_until(s, r'Display Desktop', 6)
                if 'Display Desktop' in d:
                    s.sendall(b'n\r\n')
                read_until(s, r'[\$#] ', 10)
                return s
            s.close()
        except Exception:
            pass
        time.sleep(8)
    return None

s = root_login()
if s is None:
    print('guest telnet login failed'); sys.exit(1)

# 2. fetch and install the autostart configuration
s.sendall(b"cd /tmp; rm -f stage8-*.sh; (echo binary; echo 'get stage8-guest-autostart.sh'; echo 'get stage8-kde-session.sh'; echo 'get stage8-xfce-session.sh'; echo quit) | tftp 192.168.1.10\r\n")
time.sleep(4)
buf = run_guest_cmd(s, "sh /tmp/stage8-guest-autostart.sh %s /tmp/stage8-%s-session.sh" % (mode, mode), r'AUTOSTART_INSTALLED', 60)
print('install:', 'ok' if 'AUTOSTART_INSTALLED' in buf else 'FAILED')
for line in buf.splitlines():
    if 'AUTOSTART_INSTALLED' in line or 'reunix-desktop' in line or 'xdm.disabled' in line:
        print('  ' + line.strip())
if 'AUTOSTART_INSTALLED' not in buf:
    print(buf[-1500:]); sys.exit(1)

if not skip_reboot:
    # 3. reboot the guest so init runs the rc2 autostart entry
    s.close()
    mon('system_reset', 2)
    print('rebooting guest; waiting for desktop autostart...')
    time.sleep(85)

    # reconnect after boot and confirm the desktop processes, no xdm
    s = root_login()
    if s is None:
        print('post-reboot guest telnet login failed'); sys.exit(1)
    time.sleep(5)
    ps_all = run_guest_cmd(s, '/usr/bin/ps -ef', r'__NEVER__', 4)
    lines = [l.strip() for l in ps_all.splitlines()]
    print('xdm processes (expect none):', [l for l in lines if 'xdm' in l])
    print('X server:', [l for l in lines if '/usr/X/bin/X' in l])
    wanted = ('kwm', 'kpanel', 'kfm', 'xfwm', 'xfce', 'xterm', 'xftree')
    print('--- desktop processes after boot ---')
    print('\n'.join(l for l in lines if any(l.endswith(w) or ('/' + w) in l or (' ' + w + ' ') in l for w in wanted)))
    print('--- processes after boot ---')
    print(buf.strip())

# 4. capture the booted desktop with the QEMU monitor
mon('screendump ' + shot, 1.5)
s.close()
PY

if command -v sips >/dev/null 2>&1; then
    sips -s format png "$SHOT_PPM" --out "$SHOT_PNG" >/dev/null
elif command -v magick >/dev/null 2>&1; then
    magick "$SHOT_PPM" "$SHOT_PNG"
fi
rm -f "$SHOT_PPM"
echo "[stage8] screenshot: $SHOT_PNG"

if [ "${KEEP_QEMU:-0}" != "1" ] && [ "${AUTOSTART_SKIP_REBOOT:-0}" != "1" ]; then
    echo "[stage8] VM left running; stop QEMU with monitor 'quit' on port $MON_PORT"
fi
