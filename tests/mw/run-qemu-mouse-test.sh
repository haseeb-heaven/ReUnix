#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Pixel-level QEMU verification that the PS/2 mouse cursor renders on screen
# and moves cleanly across frames without leaving ghost trails.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_NUM="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
IMAGE="${ROOT_DIR}/build-x86/reunix-${VERSION_NUM}-x86.img"
WORK_DIR="$(mktemp -d)"

cleanup() {
    if [ -f "${WORK_DIR}/qemu.pid" ]; then
        kill "$(cat "${WORK_DIR}/qemu.pid" 2>/dev/null)" 2>/dev/null || true
    fi
    rm -rf "${WORK_DIR}"
}
trap cleanup EXIT

if [ ! -f "${IMAGE}" ]; then
    echo "Missing image: ${IMAGE}" >&2
    exit 2
fi

cp "${IMAGE}" "${WORK_DIR}/test.img"
qemu-system-i386 -M pc -m 128M -snapshot \
    -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
    -vga std -display none \
    -serial file:"${WORK_DIR}/serial.log" \
    -monitor unix:"${WORK_DIR}/mon.sock",server,nowait \
    -pidfile "${WORK_DIR}/qemu.pid" -daemonize

i=0
while [ "${i}" -lt 30 ]; do
    if grep -q "REUNIX_RTC_OK" "${WORK_DIR}/serial.log" 2>/dev/null; then
        break
    fi
    sleep 1
    i=$((i + 1))
done
sleep 4

attempt=0
while [ "${attempt}" -lt 4 ]; do
    printf "sendkey ctrl-d\n" | nc -w 1 -U "${WORK_DIR}/mon.sock" >/dev/null 2>&1 || true
    j=0
    while [ "${j}" -lt 8 ]; do
        if grep -q "REUNIX_FB_OK" "${WORK_DIR}/serial.log" 2>/dev/null; then
            sleep 3
            break 2
        fi
        sleep 1
        j=$((j + 1))
    done
    attempt=$((attempt + 1))
done

if ! grep -q "REUNIX_FB_OK" "${WORK_DIR}/serial.log" 2>/dev/null; then
    echo "FAIL: framebuffer did not initialize" >&2
    exit 1
fi

printf "screendump %s/before.ppm\n" "${WORK_DIR}" | nc -w 1 -U "${WORK_DIR}/mon.sock" >/dev/null 2>&1 || true
sleep 0.3

# Move PS/2 mouse from (640,360) to (760,440).
printf "mouse_move 60 40\n" | nc -w 1 -U "${WORK_DIR}/mon.sock" >/dev/null 2>&1 || true
sleep 0.1
printf "mouse_move 60 40\n" | nc -w 1 -U "${WORK_DIR}/mon.sock" >/dev/null 2>&1 || true
sleep 0.4

printf "screendump %s/after.ppm\nquit\n" "${WORK_DIR}" | nc -w 1 -U "${WORK_DIR}/mon.sock" >/dev/null 2>&1 || true
sleep 1

python3 - "${WORK_DIR}/before.ppm" "${WORK_DIR}/after.ppm" << 'PYEOF'
import sys

def read_ppm(path):
    with open(path, "rb") as f:
        assert f.readline().strip() == b"P6"
        line = f.readline()
        while line.startswith(b"#"):
            line = f.readline()
        w, h = map(int, line.split())
        _ = f.readline()
        return w, h, f.read(w * h * 3)

def diff_box(w, d1, d2, cx, cy, r=20):
    changed = 0
    for y in range(max(0, cy - r), min(720, cy + r)):
        for x in range(max(0, cx - r), min(1280, cx + r)):
            off = (y * w + x) * 3
            if d1[off:off+3] != d2[off:off+3]:
                changed += 1
    return changed

w, h, b = read_ppm(sys.argv[1])
w2, h2, a = read_ppm(sys.argv[2])
assert (w, h) == (1280, 720) and (w2, h2) == (1280, 720)
old_changed = diff_box(w, b, a, 640, 360, 20)
new_changed = diff_box(w, b, a, 760, 440, 20)
untouched_changed = diff_box(w, b, a, 200, 500, 20)
print(f"PIXEL_DIFF old(640,360)={old_changed} new(760,440)={new_changed} untouched={untouched_changed}")
assert old_changed > 10 and new_changed > 10 and untouched_changed == 0
print("PASS qemu-mouse-cursor")
PYEOF
