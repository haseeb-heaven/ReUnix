#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# W5 boot/shutdown verification in QEMU: ordered service startup from
# /etc/usvc.conf, supervisor launch, unclean-shutdown crash recovery on a
# second boot, clean shutdown stopping services, and ACPI poweroff causing
# the QEMU process to exit on its own.
set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_NUM="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
IMAGE="${ROOT_DIR}/build-x86/reunix-${VERSION_NUM}-x86.img"
V7FS="${ROOT_DIR}/build/v7fs_tool"
WORK_DIR="$(mktemp -d)"

cleanup() {
    if [ -n "${WRITER_PID:-}" ]; then kill "${WRITER_PID}" 2>/dev/null || true; fi
    rm -rf "${WORK_DIR}"
}
trap cleanup EXIT

if ! command -v qemu-system-i386 >/dev/null 2>&1; then
    echo "missing qemu-system-i386" >&2
    exit 2
fi
if [ ! -f "${IMAGE}" ]; then
    echo "build the image first: ./tools/build-reunix-image.sh" >&2
    exit 2
fi

cp "${IMAGE}" "${WORK_DIR}/test.img"
"${V7FS}" mknod "${WORK_DIR}/test.img" a /dev/sr0 020666 3 0
cat > "${WORK_DIR}/profile" <<'EOF'
PATH=/usr/bin:/bin
export PATH
/etc/mount /dev/hd0e /usr >/dev/null 2>&1
exec /bin/sh < /dev/sr0 > /dev/sr0 2>&1
EOF
"${V7FS}" put "${WORK_DIR}/test.img" a "${WORK_DIR}/profile" /.profile 0755

LOG="${WORK_DIR}/serial.log"
mkfifo "${WORK_DIR}/in"
(
    sleep 14
    printf '/usr/bin/usvc boot\n'
    sleep 3
    printf '/usr/bin/usvc status syslogd\n'
    sleep 2
    printf '/usr/bin/usvc status devmgr\n'
    sleep 2
    printf '/usr/bin/usvc status netcfg\n'
    sleep 2
    printf '/usr/bin/usvc boot\n'
    sleep 3
    printf '/usr/bin/usvc shutdown\n'
    sleep 30
) > "${WORK_DIR}/in" &
WRITER_PID=$!

START=$(date +%s)
timeout 90 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
    -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
    -nic none -vga std -display none -serial stdio -monitor none \
    < "${WORK_DIR}/in" > "${LOG}" 2>&1
QRC=$?
END=$(date +%s)
ELAPSED=$((END - START))
kill "${WRITER_PID}" 2>/dev/null || true
WRITER_PID=""

fail=0
check() {
    pattern="$1"
    if ! grep -a -q "$pattern" "${LOG}"; then
        echo "missing marker: $pattern" >&2
        fail=1
    fi
}

check 'USVC_RECOVERY_CLEAN'
check 'USVC_BOOT started=3 failed=0 skipped=0'
check 'USVC_SUPERVISOR pid='
check 'USVC_RUNNING syslogd pid='
check 'USVC_EXITED devmgr status=0'
check 'USVC_EXITED netcfg status=0'
check 'USVC_RECOVERY_START unclean_marker=present'
check 'USVC_RECOVERY_DONE'
check 'USVC_SHUTDOWN_CLEAN'
check 'REUNIX_POWEROFF_REQUESTED'
if [ "${QRC}" -eq 124 ]; then
    echo "qemu timed out: poweroff did not exit the guest" >&2
    fail=1
fi
if [ "${ELAPSED}" -gt 60 ]; then
    echo "qemu took ${ELAPSED}s (expected shutdown well before 60s)" >&2
    fail=1
fi

if [ "${fail}" -ne 0 ]; then
    echo "FAIL kernel-w5-boot" >&2
    tr -d '\000' < "${LOG}" | tail -60 >&2
    exit 1
fi
echo "PASS kernel-w5-boot qrc=${QRC} elapsed=${ELAPSED}s"
