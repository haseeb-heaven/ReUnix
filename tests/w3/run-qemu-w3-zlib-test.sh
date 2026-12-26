#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Boot the V7 guest, run the real upstream zlib 1.3.1 round-trip probe, require the marker.
set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_NUM="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
IMAGE="${REUNIX_W3_IMAGE:-${ROOT_DIR}/build-x86/reunix-${VERSION_NUM}-x86.img}"
V7FS="${ROOT_DIR}/build/v7fs_tool"
WORK_DIR="$(mktemp -d)"
trap 'rm -rf "${WORK_DIR}"' EXIT

if ! command -v qemu-system-i386 >/dev/null 2>&1; then
    echo "missing qemu-system-i386" >&2
    exit 2
fi
if [ ! -f "${IMAGE}" ] || [ ! -x "${V7FS}" ]; then
    echo "build the image first: ./tools/build-reunix-image.sh (or set REUNIX_W3_IMAGE)" >&2
    exit 2
fi

sh "${ROOT_DIR}/tools/w3/build-deps.sh" zlib > /dev/null
"${ROOT_DIR}/tools/w3/i386-reunix-cc" -o "${WORK_DIR}/w3zlib" "${ROOT_DIR}/os/user/cmd_w3_zlib_test.c" -lz

cp "${IMAGE}" "${WORK_DIR}/test.img"
"${V7FS}" put "${WORK_DIR}/test.img" e "${WORK_DIR}/w3zlib" /bin/w3zlib 0755
"${V7FS}" mknod "${WORK_DIR}/test.img" a /dev/sr0 020666 3 0
cat > "${WORK_DIR}/profile" <<'PROFILE'
PATH=/usr/bin:/bin
export PATH
/etc/mount /dev/hd0e /usr >/dev/null 2>&1
exec /bin/sh < /dev/sr0 > /dev/sr0 2>&1
PROFILE
"${V7FS}" put "${WORK_DIR}/test.img" a "${WORK_DIR}/profile" /.profile 0755

LOG="${WORK_DIR}/serial.log"
(
    sleep 14
    printf '/usr/bin/w3zlib\n'
    sleep 5
) | timeout 60 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
        -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
        -nic none -vga std -display none -serial stdio -monitor none > "${LOG}" 2>&1 || true

if grep -q "REUNIX_W3_ZLIB_OK" "${LOG}"; then
    grep "REUNIX_W3_ZLIB" "${LOG}" | tr -d '\000'
    echo "PASS w3-zlib-upstream"
    exit 0
fi
echo "FAIL w3-zlib-upstream" >&2
tr -d '\000' < "${LOG}" | tail -30 >&2
exit 1
