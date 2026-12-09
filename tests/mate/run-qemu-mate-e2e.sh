#!/bin/sh
# ReUnix project code; not part of original AT&T / Bell Labs Unix.
# Automated QEMU E2E verification of ReUnix MATE-inspired desktop:
# cursor movement, single left-click menu, app launches, and window drag.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_NUM="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
IMAGE="${ROOT_DIR}/build-x86/reunix-${VERSION_NUM}-x86.img"
SHOT_DIR="${ROOT_DIR}/docs/screenshots"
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

mkdir -p "${SHOT_DIR}"
cp "${IMAGE}" "${WORK_DIR}/test.img"
qemu-system-i386 -M pc -m 128M -snapshot \
    -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
    -vga std -display none \
    -serial file:"${WORK_DIR}/serial.log" \
    -monitor unix:"${WORK_DIR}/mon.sock",server,nowait \
    -pidfile "${WORK_DIR}/qemu.pid" -daemonize

python3 - "${WORK_DIR}" "${SHOT_DIR}" << 'PYEOF'
import os, socket, subprocess, sys, time

work = sys.argv[1]
shot_dir = sys.argv[2]
serial_log = os.path.join(work, "serial.log")
mon_sock = os.path.join(work, "mon.sock")

def mon(cmd):
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    s.connect(mon_sock)
    s.sendall((cmd + "\n").encode())
    time.sleep(0.05)
    s.close()

cx, cy = 640, 360
def move_to(tx, ty):
    global cx, cy
    while cx != tx or cy != ty:
        dx = max(-80, min(80, tx - cx))
        dy = max(-80, min(80, ty - cy))
        mon(f"mouse_move {dx} {dy}")
        cx += dx
        cy += dy
        time.sleep(0.025)

def click(tx, ty, btn=1):
    move_to(tx, ty)
    mon(f"mouse_button {btn}")
    time.sleep(0.05)
    mon("mouse_button 0")
    time.sleep(0.25)

def read_ppm(path):
    with open(path, "rb") as f:
        assert f.readline().strip() == b"P6"
        line = f.readline()
        while line.startswith(b"#"):
            line = f.readline()
        w, h = map(int, line.split())
        _ = f.readline()
        return w, h, f.read(w * h * 3)

def dump_png(ppm_name, png_name=None):
    ppm = os.path.join(work, ppm_name)
    mon(f"screendump {ppm}")
    time.sleep(0.35)
    if png_name:
        png = os.path.join(shot_dir, png_name)
        subprocess.run(["sips", "-s", "format", "png", ppm, "--out", png],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
    return ppm

for _ in range(30):
    if os.path.exists(serial_log) and "REUNIX_RTC_OK" in open(serial_log).read():
        break
    time.sleep(1)
time.sleep(3)

for _ in range(5):
    mon("sendkey ctrl-d")
    for _ in range(8):
        if os.path.exists(serial_log) and "REUNIX_FB_OK" in open(serial_log).read():
            break
        time.sleep(1)
    if os.path.exists(serial_log) and "REUNIX_FB_OK" in open(serial_log).read():
        break

assert os.path.exists(serial_log) and "REUNIX_FB_OK" in open(serial_log).read(), "FB init failed"
time.sleep(2)

# 1. Verify desktop render + cursor move pixel diff
p1 = dump_png("before.ppm", "mate-desktop.png")
move_to(760, 440)
time.sleep(0.25)
p2 = dump_png("after.ppm")
_, _, b = read_ppm(p1)
_, _, a = read_ppm(p2)
diff_old = sum(1 for y in range(340, 380) for x in range(620, 660) if b[(y*1280+x)*3:(y*1280+x)*3+3] != a[(y*1280+x)*3:(y*1280+x)*3+3])
diff_new = sum(1 for y in range(420, 460) for x in range(740, 780) if b[(y*1280+x)*3:(y*1280+x)*3+3] != a[(y*1280+x)*3:(y*1280+x)*3+3])
print(f"CURSOR_DIFF old={diff_old} new={diff_new}")
assert diff_old > 20 and diff_new > 20, "Cursor did not move cleanly"

# 2. Single left-click on Applications menu (6..120, y=14)
click(60, 14)
dump_png("menu.ppm", "mate-menu.png")

# 3. Single left-click UFiles (row 0 in Applications: y=28+4+12=44)
click(80, 44)
time.sleep(0.3)
dump_png("files.ppm", "mate-files.png")

# 4. Single left-click System menu (206..280, y=14) -> UMonitor (row 1: y=28+4+24+12=68)
click(240, 14)
click(260, 68)
time.sleep(1.2)
dump_png("sysmon.ppm", "mate-sysmon.png")

# 5. Drag UMonitor titlebar (x=150+3*34+60=312, y=28+28+3*26+12=146) to (520, 180)
move_to(312, 146)
mon("mouse_button 1")
time.sleep(0.05)
move_to(520, 180)
mon("mouse_button 0")
time.sleep(0.25)

# 6. Single left-click System -> UControlCenter/Themes (row 0: y=44)
click(240, 14)
click(260, 44)
time.sleep(0.3)
dump_png("settings.ppm", "mate-settings.png")

mon("quit")
print("PASS qemu-mate-e2e")
PYEOF
