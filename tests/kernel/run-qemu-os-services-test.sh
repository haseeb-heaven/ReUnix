#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Verify native upkg package manager and usvc service supervisor in QEMU (-nic none).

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
    sleep 12
    printf '/usr/bin/upkg install mate-branding 0.0.4 /usr/bin/dbus-daemon\n'
    sleep 2
    printf '/usr/bin/upkg list\n'
    sleep 2
    printf '/usr/bin/upkg verify mate-branding\n'
    sleep 2
    printf '/usr/bin/upkg remove mate-branding\n'
    sleep 2
    printf '/usr/bin/usvc run elfhello /usr/bin/elfhello\n'
    sleep 4
) | timeout 90 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
        -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
        -nic none -vga std -display none -serial stdio -monitor none > "${LOG}" 2>&1 || true

if grep -q "UPKG_VERIFY_OK mate-branding" "${LOG}" && \
   grep -q "REUNIX_ELF32_EXEC_OK" "${LOG}" && \
   grep -q "USVC_EXITED elfhello" "${LOG}"; then
    echo "PASS kernel-os-services"
    exit 0
fi

echo "FAIL kernel-os-services" >&2
tr -d '\000' < "${LOG}" | tail -40 >&2
exit 1
