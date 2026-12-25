#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Verify the kernel trap/panic path prints register and CPU state and halts
# cleanly.  Boots the image, then injects an NMI through the QEMU monitor;
# NMI has no user handler and must take the kernel trap/panic diagnostic path.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_NUM="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
IMAGE="${ROOT_DIR}/build-x86/reunix-${VERSION_NUM}-x86.img"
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
    echo "build the image first: tools/build-reunix-image.sh" >&2
    exit 2
fi

cp "${IMAGE}" "${WORK_DIR}/test.img"
LOG="${WORK_DIR}/serial.log"

(
    sleep 12
    printf 'nmi\n'
    sleep 3
) | timeout 30 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
        -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
        -vga std -display none -serial file:"${LOG}" -monitor stdio \
        > "${WORK_DIR}/monitor.out" 2>&1 || true

ok=1
for marker in \
    "REUNIX_ROOTFS_OK" \
    "REUNIX_INIT_OK" \
    "cr0=" \
    "eip=" \
    "trap type 2" \
    "panic: trap" \
    "panic: halted"; do
    if ! grep -q "${marker}" "${LOG}"; then
        echo "missing panic marker: ${marker}" >&2
        ok=0
    fi
done

if [ "${ok}" -eq 1 ]; then
    echo "PASS kernel-panic-path"
    exit 0
fi

echo "FAIL kernel-panic-path" >&2
tr -d '\000' < "${LOG}" | tail -40 >&2
exit 1
