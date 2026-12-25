#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Boot the IA-32 ReUnix image in QEMU at several RAM sizes and verify the
# kernel's E820 discovery, usable/reserved split, and coremap free/allocated
# accounting reported by vmstat(1) over a serial shell.
#
# Exit status: 0 = all configurations PASS, 1 = a configuration FAILed,
# 2 = at least one configuration could not be run (UNSUPPORTED), never PASS.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_NUM="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
IMAGE="${REUNIX_MEMORY_IMAGE:-${ROOT_DIR}/build-x86/reunix-${VERSION_NUM}-x86.img}"
V7FS="${ROOT_DIR}/build/v7fs_tool"
SIZES="${REUNIX_MEMORY_SIZES:-16 32 128 512 1024 4096}"
BOOT_WAIT="${REUNIX_MEMORY_BOOT_WAIT:-10}"
MAX_DIRECT_KIB=1044480

WORK_DIR="$(mktemp -d)"
cleanup() {
    rm -rf "${WORK_DIR}"
}
trap cleanup EXIT

if ! command -v qemu-system-i386 >/dev/null 2>&1; then
    echo "UNSUPPORTED memory-matrix: qemu-system-i386 not installed"
    exit 2
fi
if [ ! -f "${IMAGE}" ]; then
    echo "UNSUPPORTED memory-matrix: image not built (${IMAGE})"
    exit 2
fi
if [ ! -x "${V7FS}" ]; then
    echo "UNSUPPORTED memory-matrix: missing ${V7FS}"
    exit 2
fi

cp "${IMAGE}" "${WORK_DIR}/base.img"
"${V7FS}" mknod "${WORK_DIR}/base.img" a /dev/sr0 020666 3 0
cat > "${WORK_DIR}/profile" <<'EOF'
PATH=/usr/bin:/bin
export PATH
/etc/mount /dev/hd0e /usr >/dev/null 2>&1
exec /bin/sh < /dev/sr0 > /dev/sr0 2>&1
EOF
"${V7FS}" put "${WORK_DIR}/base.img" a "${WORK_DIR}/profile" /.profile 0755

failures=0
unsupported=0

for size_mb in ${SIZES}; do
    log="${WORK_DIR}/serial-${size_mb}.log"
    cp "${WORK_DIR}/base.img" "${WORK_DIR}/disk-${size_mb}.img"

    (
        sleep "${BOOT_WAIT}"
        printf '/usr/bin/vmstat\n'
        sleep 3
    ) | timeout "${QEMU_TIMEOUT:-18}" qemu-system-i386 -M pc -m "${size_mb}" -rtc base=utc \
            -drive "file=${WORK_DIR}/disk-${size_mb}.img,format=raw,media=disk" \
            -vga std -display none -serial stdio -monitor none \
            > "${log}" 2>&1 || true

    clean="$(tr -d '\000' < "${log}")"
    boot_line="$(printf '%s\n' "${clean}" | grep -a '^mem = ' | head -1 || true)"
    detected_line="$(printf '%s\n' "${clean}" | grep -a '^memory   detected: ' | head -1 || true)"
    free_line="$(printf '%s\n' "${clean}" | grep -a '^memory   free: ' | head -1 || true)"

    if [ -z "${boot_line}" ] || [ -z "${detected_line}" ] || [ -z "${free_line}" ]; then
        if printf '%s\n' "${clean}" | grep -q 'Could not allocate\|cannot set up guest memory'; then
            echo "UNSUPPORTED memory-${size_mb}M: QEMU could not allocate guest RAM on this host"
            unsupported=$((unsupported + 1))
            continue
        fi
        echo "FAIL memory-${size_mb}M: kernel did not report memory (tail follows)"
        printf '%s\n' "${clean}" | tail -15
        failures=$((failures + 1))
        continue
    fi

    detected="$(printf '%s\n' "${detected_line}" | sed -n 's/.*detected: \([0-9][0-9]*\) KiB.*/\1/p' | head -1)"
    reserved="$(printf '%s\n' "${detected_line}" | sed -n 's/.*reserved: \([0-9][0-9]*\) KiB.*/\1/p' | head -1)"
    usable="$(printf '%s\n' "${detected_line}" | sed -n 's/.*usable: \([0-9][0-9]*\) KiB.*/\1/p' | head -1)"
    free_kib="$(printf '%s\n' "${free_line}" | sed -n 's/.*free: \([0-9][0-9]*\) KiB.*/\1/p' | head -1)"
    allocated="$(printf '%s\n' "${free_line}" | sed -n 's/.*allocated: \([0-9][0-9]*\) KiB.*/\1/p' | head -1)"

    status="PASS"
    reason=""
    size_kib=$((size_mb * 1024))

    if [ -z "${detected}" ] || [ -z "${reserved}" ] || [ -z "${usable}" ] || \
       [ -z "${free_kib}" ] || [ -z "${allocated}" ]; then
        status="FAIL"; reason="could not parse vmstat fields"
    elif [ "${usable}" -le 0 ] || [ "${detected}" -le 0 ]; then
        status="FAIL"; reason="zero detected or usable memory"
    elif [ "${usable}" -gt "${detected}" ]; then
        status="FAIL"; reason="usable > detected"
    elif [ "${reserved}" -ne $((detected - usable)) ]; then
        status="FAIL"; reason="reserved != detected - usable"
    elif [ "${usable}" -gt "${MAX_DIRECT_KIB}" ]; then
        status="FAIL"; reason="usable exceeds 1020 MiB IA-32 direct-map limit"
    elif [ "${free_kib}" -gt "${usable}" ]; then
        status="FAIL"; reason="free > usable"
    elif [ "${allocated}" -ne $((usable - free_kib)) ]; then
        status="FAIL"; reason="allocated != usable - free"
    elif [ "${free_kib}" -le 0 ]; then
        status="FAIL"; reason="no free pages after boot"
    elif [ "${detected}" -gt "${size_kib}" ] || \
         [ "${detected}" -lt $((size_kib - 1024)) ]; then
        status="FAIL"; reason="detected RAM does not match configured QEMU RAM (minus <=1 MiB E820 holes)"
    elif [ "${size_mb}" -ge 1024 ] && [ "${reserved}" -lt $((detected - MAX_DIRECT_KIB)) ]; then
        status="FAIL"; reason="RAM above direct map not accounted as reserved"
    fi

    if [ "${status}" = "PASS" ]; then
        echo "PASS memory-${size_mb}M detected=${detected}KiB reserved=${reserved}KiB usable=${usable}KiB allocated=${allocated}KiB free=${free_kib}KiB"
    else
        echo "FAIL memory-${size_mb}M reason=${reason} detected=${detected}KiB reserved=${reserved}KiB usable=${usable}KiB allocated=${allocated}KiB free=${free_kib}KiB"
        failures=$((failures + 1))
    fi
done

if [ "${failures}" -ne 0 ]; then
    echo "FAIL memory-matrix: ${failures} configuration(s) failed"
    exit 1
fi
if [ "${unsupported}" -ne 0 ]; then
    echo "UNSUPPORTED memory-matrix: ${unsupported} configuration(s) could not be run"
    exit 2
fi
echo "PASS memory-matrix"
exit 0
