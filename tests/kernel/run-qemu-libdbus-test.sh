#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Verify libdbus-1.a + dbus-1.pc against /usr/bin/dbus-daemon in QEMU.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_NUM="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
IMAGE="${ROOT_DIR}/build-x86/reunix-${VERSION_NUM}-x86.img"
V7FS="${ROOT_DIR}/build/v7fs_tool"
SYSROOT_CC="${ROOT_DIR}/build-x86/sysroot/bin/i386-trueunix-cc"
SYSROOT_PC="${ROOT_DIR}/build-x86/sysroot/bin/i386-trueunix-pkg-config"
WORK_DIR="$(mktemp -d)"

cleanup() {
    rm -rf "${WORK_DIR}"
}
trap cleanup EXIT

if ! command -v qemu-system-i386 >/dev/null 2>&1; then
    echo "missing qemu-system-i386" >&2
    exit 2
fi

if [ ! -f "${IMAGE}" ] || [ ! -x "${V7FS}" ]; then
    echo "build the image first: ./tools/build-reunix-image.sh" >&2
    exit 2
fi

"${ROOT_DIR}/tools/build-trueunix-sysroot.sh"
if ! "${SYSROOT_PC}" --exists dbus-1; then
    echo "FAIL kernel-libdbus: dbus-1.pc not found" >&2
    exit 1
fi

"${SYSROOT_CC}" -Wall -Wextra -o "${WORK_DIR}/libdbustest" \
    "${ROOT_DIR}/os/user/cmd_libdbustest.c" \
    $("${SYSROOT_PC}" --cflags --libs dbus-1)

cp "${IMAGE}" "${WORK_DIR}/test.img"
"${V7FS}" put "${WORK_DIR}/test.img" e "${WORK_DIR}/libdbustest" /bin/libdbustest 0755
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
    printf '/usr/bin/dbus-daemon &\n'
    sleep 2
    printf '/usr/bin/libdbustest\n'
    sleep 5
) | timeout 90 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
        -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
        -nic none -vga std -display none -serial stdio -monitor none > "${LOG}" 2>&1 || true

if grep -q "REUNIX_LIBDBUS_OK" "${LOG}"; then
    echo "PASS kernel-libdbus"
    exit 0
fi

echo "FAIL kernel-libdbus" >&2
tr -d '\000' < "${LOG}" | tail -40 >&2
exit 1
