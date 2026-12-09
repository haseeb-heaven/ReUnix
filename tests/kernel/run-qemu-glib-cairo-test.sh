#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Verify GLib 2.0 + GIO + Cairo Xlib surface end-to-end against /usr/bin/Xorg in QEMU.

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
for pkg in glib-2.0 gobject-2.0 gio-2.0 gio-unix-2.0 cairo x11; do
    if ! "${SYSROOT_PC}" --exists "${pkg}"; then
        echo "FAIL kernel-glib-cairo: missing ${pkg}.pc" >&2
        exit 1
    fi
done

"${SYSROOT_CC}" -Wall -Wextra -o "${WORK_DIR}/glib_cairo_test" \
    "${ROOT_DIR}/os/user/cmd_glib_cairo_test.c" \
    $("${SYSROOT_PC}" --cflags --libs glib-2.0 gio-unix-2.0 cairo x11)

cp "${IMAGE}" "${WORK_DIR}/test.img"
"${V7FS}" put "${WORK_DIR}/test.img" e "${WORK_DIR}/glib_cairo_test" /bin/glibtest 0755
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
    printf '/usr/bin/Xorg &\n'
    sleep 3
    printf '/usr/bin/glibtest\n'
    sleep 6
) | timeout 90 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
        -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
        -nic none -vga std -display none -serial stdio -monitor none > "${LOG}" 2>&1 || true

if grep -q "REUNIX_GLIB_CAIRO_OK" "${LOG}"; then
    echo "PASS kernel-glib-cairo"
    exit 0
fi

echo "FAIL kernel-glib-cairo" >&2
tr -d '\000' < "${LOG}" | tail -40 >&2
exit 1
