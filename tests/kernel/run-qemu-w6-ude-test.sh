#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Workstream 6 guest validation: UDE pointer + GUI application suite in QEMU.
# Drives the real desktop through QEMU monitor input and captures screenshots.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_STR="$(tr -d '[:space:]' < "${ROOT_DIR}/VERSION")"
VERSION_NUM="$(printf '%s' "${VERSION_STR}" | sed -n '1s/-[^-]*$//p')"
ARTIFACT_ID="${VERSION_NUM}"
case "${VERSION_STR}" in
    *-v[0-9]*) ARTIFACT_ID="${VERSION_STR##*-}-${VERSION_NUM}" ;;
    *) ;;
esac
IMAGE="${REUNIX_IMAGE:-${ROOT_DIR}/build-x86/reunix-${ARTIFACT_ID}-x86.img}"
V7FS="${ROOT_DIR}/build/v7fs_tool"
V7MON="${ROOT_DIR}/build/v7mon"
WORK_DIR="${W6_WORK_DIR:-$(mktemp -d)}"
SHOT_DIR="${W6_SHOT_DIR:-${WORK_DIR}/shots}"
KEEP_WORK="${W6_KEEP_WORK:-0}"
QEMU_PID=""

cleanup() {
    if [ -n "${QEMU_PID}" ]; then
        kill "${QEMU_PID}" 2>/dev/null || true
        wait "${QEMU_PID}" 2>/dev/null || true
    fi
    if [ "${KEEP_WORK}" = "1" ]; then
        echo "kept work dir: ${WORK_DIR}"
    else
        rm -rf "${WORK_DIR}"
    fi
}
trap cleanup EXIT

if ! command -v qemu-system-i386 >/dev/null 2>&1; then
    echo "missing qemu-system-i386" >&2
    exit 2
fi
if [ ! -f "${IMAGE}" ] || [ ! -x "${V7FS}" ] || [ ! -x "${V7MON}" ]; then
    echo "build the image and host tools first (cmake --build build, ./tools/build-reunix-image.sh)" >&2
    exit 2
fi

mkdir -p "${WORK_DIR}" "${SHOT_DIR}"
cp "${IMAGE}" "${WORK_DIR}/w6.img"
cat > "${WORK_DIR}/profile" <<'EOF'
PATH=/usr/bin:/bin
export PATH
/etc/mount /dev/hd0e /usr >/dev/null 2>&1
chmod 0600 /etc/shadow >/dev/null 2>&1
exec /bin/sh < /dev/console > /dev/console 2>&1
EOF
"${V7FS}" put "${WORK_DIR}/w6.img" a "${WORK_DIR}/profile" /.profile 0755

MON="${WORK_DIR}/mon.sock"
SERIAL="${WORK_DIR}/serial.log"
qemu-system-i386 -M pc -m 1024 -rtc base=utc \
    -drive "file=${WORK_DIR}/w6.img,format=raw,media=disk" \
    -nic none -vga std -display none -serial "file:${SERIAL}" \
    -monitor "unix:${MON},server,nowait" &
QEMU_PID=$!
for _ in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
    [ -S "${MON}" ] && break
    sleep 0.2
done

BOOTED=0
for _ in $(seq 1 200); do
    if grep -a "REUNIX_INIT_OK" "${SERIAL}" >/dev/null 2>&1; then
        BOOTED=1
        break
    fi
    sleep 0.1
done
if [ "${BOOTED}" != "1" ]; then
    echo "FAIL: guest did not reach REUNIX_INIT_OK" >&2
    exit 1
fi
sleep 1.5

SCRIPT="${WORK_DIR}/drive.script"
cat > "${SCRIPT}" <<EOF
type /usr/bin/ude &
key ret
wait 8000
click 640 315
wait 400
type root
key ret
wait 200
type root
key ret
wait 3000
shot ${SHOT_DIR}/w6-desktop.ppm
type echo W6_PTY_OK_42
key ret
wait 1500
shot ${SHOT_DIR}/w6-terminal-pty.ppm
key alt-spc
wait 500
type Screenshot
key ret
wait 1300
key c
wait 1500
shot ${SHOT_DIR}/w6-screenshot.ppm
key alt-spc
wait 500
type Documents
key ret
wait 1300
shot ${SHOT_DIR}/w6-documents.ppm
key alt-spc
wait 500
type Monitor
key ret
wait 1600
shot ${SHOT_DIR}/w6-monitor.ppm
key ctrl-alt-right
wait 700
shot ${SHOT_DIR}/w6-workspace2.ppm
key ctrl-alt-left
wait 500
key alt-tab
wait 500
shot ${SHOT_DIR}/w6-switcher.ppm
key esc
wait 300
key ctrl-q
wait 1500
type sync
key ret
wait 1500
EOF

"${V7MON}" "${MON}" "${SCRIPT}"
sleep 0.5
kill "${QEMU_PID}" 2>/dev/null || true
wait "${QEMU_PID}" 2>/dev/null || true
QEMU_PID=""

FAILURES=0
check() {
    description="$1"
    shift
    if "$@"; then
        echo "ok: ${description}"
    else
        echo "FAIL: ${description}" >&2
        FAILURES=$((FAILURES + 1))
    fi
}

if grep -a "SIGNAL 11" "${SERIAL}" >/dev/null 2>&1; then
    echo "FAIL: UDE crashed (SIGNAL 11 in serial log)" >&2
    FAILURES=$((FAILURES + 1))
fi
for shot in w6-desktop w6-terminal-pty w6-screenshot w6-documents w6-monitor w6-workspace2 w6-switcher; do
    if [ -s "${SHOT_DIR}/${shot}.ppm" ]; then
        echo "ok: captured ${shot}.ppm ($(wc -c < "${SHOT_DIR}/${shot}.ppm" | tr -d ' ') bytes)"
    else
        echo "FAIL: missing ${shot}.ppm" >&2
        FAILURES=$((FAILURES + 1))
    fi
done

SHOT_LIST=$("${V7FS}" ls "${WORK_DIR}/w6.img" a /tmp 2>/dev/null | grep "ude-shot-1.ppm" || true)
if [ -n "${SHOT_LIST}" ] && echo "${SHOT_LIST}" | grep -qv " 0 ude-shot-1"; then
    echo "ok: screenshot tool wrote /tmp/ude-shot-1.ppm (${SHOT_LIST})"
else
    echo "FAIL: /tmp/ude-shot-1.ppm missing or empty" >&2
    FAILURES=$((FAILURES + 1))
fi

if [ "${FAILURES}" -eq 0 ]; then
    echo "PASS w6-ude-guest"
    exit 0
fi
echo "FAIL w6-ude-guest (${FAILURES} checks)" >&2
exit 1
