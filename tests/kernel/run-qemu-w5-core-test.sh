#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# W5 core services and hardware verification in QEMU:
#   kernel device inventory + resource limits + PC speaker + parallel port,
#   devmgr sync/list, ulimit, audioctl, syslogd/logger, lpr/lpd spooler,
#   mountmgr (idempotent /usr + real md0 mount/umount).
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
    printf '/usr/bin/devmgr list\n'
    sleep 2
    printf '/usr/bin/devmgr sync\n'
    sleep 2
    printf '/usr/bin/w5probe\n'
    sleep 3
    printf '/usr/bin/ulimit -a\n'
    sleep 2
    printf '/usr/bin/ulimit -n 18\n'
    sleep 2
    printf '/usr/bin/audioctl tone 660 100\n'
    sleep 2
    printf '/usr/bin/audioctl off\n'
    sleep 2
    printf '/usr/bin/mountmgr -a\n'
    sleep 2
    printf '/etc/mkfs /dev/md0 4096 >/dev/null 2>&1\n'
    sleep 2
    printf '/bin/mkdir /mnt >/dev/null 2>&1\n'
    sleep 1
    printf "/bin/echo '/dev/md0 /mnt rw' >> /etc/fstab\n"
    sleep 1
    printf '/usr/bin/mountmgr -a\n'
    sleep 2
    printf '/usr/bin/mountmgr status\n'
    sleep 2
    printf '/usr/bin/mountmgr umount /mnt\n'
    sleep 2
    printf '/usr/bin/syslogd -n 2 &\n'
    sleep 1
    printf '/usr/bin/logger -t w5 core-log-one\n'
    sleep 2
    printf '/usr/bin/logger -t w5 core-log-two\n'
    sleep 2
    printf '/bin/cat /var/log/messages\n'
    sleep 2
    printf '/usr/bin/lpd -n 100 &\n'
    sleep 1
    printf '/usr/bin/lpr /etc/motd\n'
    sleep 3
    printf '/usr/bin/lpq\n'
    sleep 2
    printf '/bin/cat /var/log/lpd.log\n'
    sleep 2
) | timeout 150 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
        -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
        -nic none -vga std -display none -serial stdio -monitor none \
        -parallel "file:${WORK_DIR}/printer.out" > "${LOG}" 2>&1 || true

fail=0
check() {
    pattern="$1"
    if ! grep -a -q "$pattern" "${LOG}"; then
        echo "missing marker: $pattern" >&2
        fail=1
    fi
}

check 'W5_DEVINFO_OK'
check 'W5_DEV lp .*present=1'
check 'W5_NOFILE_OK limit=5 opened=2 refused=1'
check 'W5_FSIZE_OK limit=4 partial=4 second_errno=EFBIG'
check 'W5_NPROC_OK first_fork=ok second_fork=EAGAIN'
check 'W5_PCAUDIO_OK'
check 'W5_LP_OK present=1'
check 'W5PROBE_PASS'
check 'PCAUDIO_TONE_OK freq=660'
check 'DEVMGR_STATUS total=11 present=10'
check 'DEVMGR_SYNCED'
check 'RLIMIT_NOFILE cur=18 max=20'
check 'ULIMIT_OK'
check 'MOUNTMGR_ALREADY dev=/dev/hd0e dir=/usr'
check 'MOUNT /dev/hd0e /usr'
check 'MOUNTMGR_MOUNTED dev=/dev/md0 dir=/mnt'
check 'MOUNTMGR_UMOUNTED dev=/dev/md0 dir=/mnt'
check 'SYSLOGD_MSG w5: core-log-one'
check 'SYSLOGD_MSG w5: core-log-two'
check 'SYSLOGD_EXIT count=2'
check 'core-log-two'
check 'LOGGER_SENT'
check 'LP_QUEUED job=dfA0001'
check 'LPD_PRINTED job=dfA0001'
check 'LP_JOBS n=0'

if ! grep -a -q 'REUNIX_PARALLEL_PRINT_OK' "${WORK_DIR}/printer.out" 2>/dev/null; then
    echo "parallel printer output missing REUNIX_PARALLEL_PRINT_OK" >&2
    fail=1
fi
if ! grep -a -q 'ReUnix' "${WORK_DIR}/printer.out" 2>/dev/null; then
    echo "parallel printer output missing motd job" >&2
    fail=1
fi

if [ "${fail}" -ne 0 ]; then
    echo "FAIL kernel-w5-core" >&2
    tr -d '\000' < "${LOG}" | tail -60 >&2
    exit 1
fi
echo "PASS kernel-w5-core"
