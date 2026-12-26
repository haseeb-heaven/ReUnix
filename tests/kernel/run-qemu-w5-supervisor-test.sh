#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# W5 service supervisor verification in QEMU: dependency ordering, oneshot
# success/failure, dependency failure propagation, restart-on-failure with
# max-restarts and give-up, stop, and status/list reporting.
set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_NUM="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
IMAGE="${ROOT_DIR}/build-x86/reunix-${VERSION_NUM}-x86.img"
V7FS="${ROOT_DIR}/build/v7fs_tool"
WORK_DIR="$(mktemp -d)"

cleanup() {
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
cat > "${WORK_DIR}/usvc.conf" <<'EOF'
service longrun type=daemon restart=always max=2 delay=50 cmd=/usr/bin/svctest 0 0
service flaky type=daemon restart=on-failure max=2 delay=50 after=longrun cmd=/usr/bin/svctest 300 3
service failing type=oneshot restart=never cmd=/usr/bin/svctest 10 7
service dependent type=oneshot restart=never after=failing cmd=/usr/bin/devmgr status
EOF
"${V7FS}" put "${WORK_DIR}/test.img" a "${WORK_DIR}/usvc.conf" /etc/usvc.conf 0644
cat > "${WORK_DIR}/profile" <<'EOF'
PATH=/usr/bin:/bin
export PATH
/etc/mount /dev/hd0e /usr >/dev/null 2>&1
exec /bin/sh < /dev/sr0 > /dev/sr0 2>&1
EOF
"${V7FS}" put "${WORK_DIR}/test.img" a "${WORK_DIR}/profile" /.profile 0755

LOG="${WORK_DIR}/serial.log"
(
    sleep 14
    printf '/usr/bin/usvc plan\n'
    sleep 2
    printf '/usr/bin/usvc start longrun\n'
    sleep 2
    printf '/usr/bin/usvc status longrun\n'
    sleep 2
    printf '/usr/bin/usvc start flaky\n'
    sleep 2
    printf '/usr/bin/usvc status flaky\n'
    sleep 2
    printf '/usr/bin/usvc supervise flaky --cycles 30 --interval 100\n'
    sleep 6
    printf '/usr/bin/usvc status flaky\n'
    sleep 2
    printf '/bin/cat /var/log/flaky.log\n'
    sleep 2
    printf '/usr/bin/usvc start failing\n'
    sleep 2
    printf '/usr/bin/usvc start dependent\n'
    sleep 2
    printf '/usr/bin/usvc status failing\n'
    sleep 2
    printf '/usr/bin/usvc stop longrun\n'
    sleep 2
    printf '/usr/bin/usvc status longrun\n'
    sleep 2
    printf '/usr/bin/usvc list\n'
    sleep 2
) | timeout 130 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
        -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
        -nic none -vga std -display none -serial stdio -monitor none \
        > "${LOG}" 2>&1 || true

fail=0
check() {
    pattern="$1"
    if ! grep -a -q "$pattern" "${LOG}"; then
        echo "missing marker: $pattern" >&2
        fail=1
    fi
}

check 'USVC_PLAN longrun flaky failing dependent'
check 'USVC_STARTED longrun pid='
check 'USVC_RUNNING longrun pid='
check 'USVC_STARTED flaky pid='
check 'USVC_RESTART flaky attempt=1'
check 'USVC_RESTART flaky attempt=2'
check 'USVC_GAVE_UP flaky restarts=2 last_status=3'
check 'USVC_FAILED flaky status=3 restarts=2'
check 'SVCCHILD_EXIT pid=.* code=3'
check 'USVC_ONESTOP_FAIL failing status=7'
check 'USVC_DEP_FAILED dependent'
check 'USVC_STOPPED longrun pid='
check 'state=stopped value=0'

if [ "${fail}" -ne 0 ]; then
    echo "FAIL kernel-w5-supervisor" >&2
    tr -d '\000' < "${LOG}" | tail -60 >&2
    exit 1
fi
echo "PASS kernel-w5-supervisor"
