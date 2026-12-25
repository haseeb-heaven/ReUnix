# shellcheck shell=bash
# ReUnix project code; not part of original AT&T Unix.
# Shared host helpers for the System V / UnixWare 1.0 desktop end-to-end suites.
# Sourced by run-e2e-kde.sh, run-e2e-xfce.sh and run-e2e-att-tools.sh.

E2E_REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
E2E_SYSV_WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"
E2E_UNIXWARE_KIT="${REUNIX_UNIXWARE_KIT:-$E2E_SYSV_WORKDIR/unixware10/unixware10x86-lemu}"
E2E_EVIDENCE_DIR="${E2E_EVIDENCE_DIR:-$E2E_REPO/docs/evidence/sysv-e2e}"
E2E_WORK_ROOT="${REUNIX_SYSV_E2E_DIR:-$E2E_SYSV_WORKDIR/e2e}"

e2e_log() { printf '[e2e] %s\n' "$*"; }

e2e_blocked() {
    echo "BLOCKED $*"
    exit 2
}

e2e_detect_qemu() {
    if [ -n "${LEMU_QEMU:-}" ]; then
        printf '%s' "$LEMU_QEMU"
        return 0
    fi
    case "$(uname -s)-$(uname -m)" in
        Darwin-arm64) printf '%s' "$E2E_UNIXWARE_KIT/bin/macos-arm64/qemu-system-i386" ;;
        Linux-x86_64) printf '%s' "$E2E_UNIXWARE_KIT/bin/linux-x86_64/qemu-system-i386" ;;
        Linux-aarch64) printf '%s' "$E2E_UNIXWARE_KIT/bin/linux-aarch64/qemu-system-i386" ;;
        *) printf '' ;;
    esac
}

e2e_require_media() {
    local image="$1"
    local label="$2"
    if [ ! -f "$image" ]; then
        e2e_blocked "$label: missing out-of-tree UnixWare 1.0 image $image"
    fi
    E2E_QEMU="$(e2e_detect_qemu)"
    if [ -z "$E2E_QEMU" ] || [ ! -x "$E2E_QEMU" ]; then
        e2e_blocked "$label: missing LEMU qemu-system-i386 for $(uname -sm) under $E2E_UNIXWARE_KIT/bin"
    fi
    if ! command -v python3 >/dev/null 2>&1; then
        e2e_blocked "$label: python3 is required for the telnet/monitor driver"
    fi
}

e2e_require_free_ports() {
    local mon="$1"
    local telnet="$2"
    if nc -z 127.0.0.1 "$mon" >/dev/null 2>&1; then
        echo "FAIL: monitor port $mon is already in use (not touching another VM)" >&2
        exit 1
    fi
    if nc -z 127.0.0.1 "$telnet" >/dev/null 2>&1; then
        echo "FAIL: telnet port $telnet is already in use (not touching another VM)" >&2
        exit 1
    fi
}

e2e_fresh_overlay() {
    local base="$1"
    local out="$2"
    mkdir -p "$(dirname "$out")"
    rm -f "$out"
    cp "$base" "$out"
}

e2e_stop_qemu() {
    if [ -n "${E2E_QEMU_PID:-}" ]; then
        if [ -n "${E2E_MON_PORT:-}" ]; then
            printf 'quit\n' | nc -w 2 127.0.0.1 "$E2E_MON_PORT" >/dev/null 2>&1 || true
        fi
        sleep 1
        kill "$E2E_QEMU_PID" 2>/dev/null || true
        wait "$E2E_QEMU_PID" 2>/dev/null || true
        E2E_QEMU_PID=""
    fi
}

e2e_start_qemu() {
    local image="$1"
    local mon_port="$2"
    local telnet_port="$3"
    local ram_mb="$4"
    local tftp_dir="$5"
    local log="$6"
    local netdev

    E2E_MON_PORT="$mon_port"
    netdev="user,id=n0,net=192.168.1.0/24,host=192.168.1.10,dns=192.168.1.1,hostfwd=tcp:127.0.0.1:$telnet_port-192.168.1.112:23"
    if [ -n "$tftp_dir" ]; then
        netdev="$netdev,tftp=$tftp_dir"
    fi
    "$E2E_QEMU" \
        -name "UnixWare 1.0 Pentium PC" \
        -M pc-i440fx-11.2 -cpu pentium -m "$ram_mb" \
        -rtc base=localtime -vga std -display none \
        -drive "file=$image,if=none,id=hd0,format=qcow2" \
        -device ide-hd,drive=hd0,bus=ide.0,unit=0,cyls=987,heads=16,secs=63,bios-chs-trans=none,cmd-during-drq=on \
        -drive if=floppy,index=0,id=fd0 -global isa-fdc.fallback=144 \
        -boot order=c,menu=off -serial null \
        -netdev "$netdev" \
        -device wd8003,netdev=n0,iobase=0x300,irq=3 \
        -monitor "telnet:127.0.0.1:$mon_port,server,nowait" \
        >"$log" 2>&1 &
    E2E_QEMU_PID=$!
    local i
    for ((i=0; i<90; i++)); do
        if nc -z 127.0.0.1 "$mon_port" >/dev/null 2>&1 && nc -z 127.0.0.1 "$telnet_port" >/dev/null 2>&1; then
            return 0
        fi
        if ! kill -0 "$E2E_QEMU_PID" 2>/dev/null; then
            echo "FAIL: QEMU exited during boot; see $log" >&2
            exit 1
        fi
        sleep 1
    done
    echo "FAIL: QEMU monitor/telnet ports did not open; see $log" >&2
    exit 1
}

e2e_write_py_lib() {
    mkdir -p "$(dirname "$1")"
    cat > "$1" <<'PYEOF'
import os, re, select, socket, subprocess, sys, time

IAC, DONT, DO, WONT, WILL = 255, 254, 253, 252, 251


class Log:
    def __init__(self, path):
        self.path = path
        self.fh = open(path, 'w')

    def note(self, text):
        self.fh.write(text + '\n')
        self.fh.flush()

    def close(self):
        self.fh.close()


class Guest:
    def __init__(self, port):
        self.port = port
        self.s = None

    def _clean(self, data):
        out = bytearray()
        resp = bytearray()
        i = 0
        while i < len(data):
            b = data[i]
            if b == IAC and i + 2 < len(data):
                cmd, opt = data[i + 1], data[i + 2]
                if cmd == DO:
                    resp += bytes([IAC, WONT, opt])
                elif cmd == WILL:
                    resp += bytes([IAC, DONT, opt])
                i += 3
                continue
            out.append(b)
            i += 1
        if resp:
            try:
                self.s.sendall(bytes(resp))
            except Exception:
                pass
        return out.decode('latin1', errors='replace')

    def send(self, text):
        self.s.sendall(text.encode())

    def read_until(self, pat, timeout=15):
        buf = ''
        end = time.time() + timeout
        while time.time() < end:
            r, _, _ = select.select([self.s], [], [], 0.2)
            if r:
                try:
                    d = self.s.recv(8192)
                except Exception:
                    break
                if not d:
                    break
                buf += self._clean(d)
                if re.search(pat, buf):
                    return buf, True
        return buf, False

    def login(self):
        end = time.time() + 120
        while time.time() < end:
            try:
                self.s = socket.create_connection(('127.0.0.1', self.port), timeout=5)
                self.s.setblocking(False)
            except Exception:
                time.sleep(2)
                continue
            self.send('\n')
            out, ok = self.read_until(r'login:', 8)
            if ok:
                break
            try:
                self.s.close()
            except Exception:
                pass
            self.s = None
            time.sleep(2)
        else:
            return False
        self.send('user\n')
        out, ok = self.read_until(r'Password:', 20)
        if not ok:
            return False
        self.send('user\n')
        out, ok = self.read_until(r'\(y/n\)\?|[\$#] ', 25)
        if '(y/n)?' in out:
            self.send('n\n')
            out, ok = self.read_until(r'[\$#] ', 15)
        if not ok:
            return False
        self.send('su -\n')
        out, ok = self.read_until(r'Password:', 20)
        if not ok:
            return False
        self.send('root\n')
        out, ok = self.read_until(r'\(y/n\)\?|# ', 20)
        if '(y/n)?' in out:
            self.send('n\n')
            out, ok = self.read_until(r'# ', 20)
        return ok

    def run(self, cmd, timeout=60):
        self.send('printf "\\n__E2E_BEGIN__\\n"; ' + cmd + '; echo __E2E_RC__$?\n')
        out, ok = self.read_until(r'__E2E_RC__[0-9]+', timeout)
        return out, ok

    def sh(self, script, timeout=120, name='/tmp/e2e_cmd.sh'):
        delim = '__E2E_SCRIPT_END__'
        payload = "cat > %s << '%s'\n%s\n%s\nsh %s; echo __E2E_RC__$?\n" % (
            name, delim, script, delim, name)
        self.send(payload)
        out, ok = self.read_until(r'__E2E_RC__[0-9]+', timeout)
        return out, ok

    def close(self):
        try:
            if self.s:
                self.s.close()
        except Exception:
            pass


class Checks:
    def __init__(self, log):
        self.log = log
        self.results = []

    def check(self, name, ok, detail=''):
        self.results.append((name, bool(ok)))
        status = 'PASS' if ok else 'FAIL'
        suffix = (' - ' + detail) if detail else ''
        self.log.note('CHECK %s %s%s' % (status, name, suffix))
        return bool(ok)

    def summary(self, marker):
        failed = [n for n, ok in self.results if not ok]
        status = 'PASS' if not failed else 'FAIL'
        self.log.note('%s_RESULT=%s total=%d failed=%d' % (marker, status, len(self.results), len(failed)))
        return not failed


def screendump(mon_port, ppm_path, png_path):
    try:
        os.remove(ppm_path)
    except OSError:
        pass
    for _ in range(5):
        try:
            m = socket.create_connection(('127.0.0.1', mon_port), timeout=5)
            m.settimeout(2)
            try:
                m.recv(1024)
            except Exception:
                pass
            m.sendall(('screendump ' + ppm_path + '\n').encode())
            time.sleep(0.8)
            m.close()
        except Exception:
            time.sleep(1)
            continue
        if os.path.exists(ppm_path) and os.path.getsize(ppm_path) > 1000:
            break
        time.sleep(1)
    if not os.path.exists(ppm_path) or os.path.getsize(ppm_path) < 1000:
        return False
    try:
        if os.path.exists(png_path):
            os.remove(png_path)
        if subprocess.call(['sips', '-s', 'format', 'png', ppm_path, '--out', png_path],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) == 0:
            return True
    except Exception:
        pass
    for tool in ('magick', 'convert'):
        try:
            if subprocess.call([tool, ppm_path, png_path],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL) == 0:
                return True
        except Exception:
            pass
    return True


def ppm_read(path):
    with open(path, 'rb') as f:
        data = f.read()
    if data[:2] != b'P6':
        raise ValueError('not a P6 ppm')
    idx = 2
    vals = []
    while len(vals) < 3:
        while idx < len(data) and data[idx:idx + 1].isspace():
            idx += 1
        if data[idx:idx + 1] == b'#':
            while idx < len(data) and data[idx:idx + 1] != b'\n':
                idx += 1
            continue
        j = idx
        while j < len(data) and not data[j:j + 1].isspace():
            j += 1
        vals.append(int(data[idx:j]))
        idx = j
    while idx < len(data) and data[idx:idx + 1].isspace():
        idx += 1
    w, h, maxv = vals
    return w, h, data[idx:]


def ppm_stats(path, step=8):
    w, h, pix = ppm_read(path)
    n = 0
    nonblack = 0
    colors = set()
    lum = 0
    for y in range(0, h, step):
        row = y * w * 3
        for x in range(0, w, step):
            o = row + x * 3
            if o + 2 >= len(pix):
                continue
            r, g, b = pix[o], pix[o + 1], pix[o + 2]
            n += 1
            if r + g + b > 24:
                nonblack += 1
            colors.add((r >> 5, g >> 5, b >> 5))
            lum += r + g + b
    return {
        'w': w,
        'h': h,
        'nonblack': nonblack / float(max(1, n)),
        'colors': len(colors),
        'mean': lum / float(3 * max(1, n)),
    }


def ppm_diff(a, b, step=8):
    wa, ha, pa = ppm_read(a)
    wb, hb, pb = ppm_read(b)
    if (wa, ha) != (wb, hb):
        return 1.0
    n = 0
    changed = 0
    for y in range(0, ha, step):
        ra = y * wa * 3
        rb = y * wb * 3
        for x in range(0, wa, step):
            oa = ra + x * 3
            ob = rb + x * 3
            if oa + 2 >= len(pa) or ob + 2 >= len(pb):
                continue
            n += 1
            if (abs(pa[oa] - pb[ob]) + abs(pa[oa + 1] - pb[ob + 1]) +
                    abs(pa[oa + 2] - pb[ob + 2])) > 40:
                changed += 1
    return changed / float(max(1, n))
PYEOF
}
