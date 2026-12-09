#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Verify kernel PT_INTERP (/usr/lib/ld.so.1) + dynamic ELF32 execution in QEMU.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_NUM="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
IMAGE="${ROOT_DIR}/build-x86/reunix-${VERSION_NUM}-x86.img"
DYN_BIN="${ROOT_DIR}/build-x86/dyntest"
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

READELF=""
for cand in llvm-readelf /opt/homebrew/opt/llvm/bin/llvm-readelf readelf; do
    if command -v "${cand}" >/dev/null 2>&1; then
        READELF="${cand}"
        break
    fi
done
if [ -z "${READELF}" ]; then
    echo "missing readelf/llvm-readelf" >&2
    exit 2
fi

if [ ! -f "${IMAGE}" ] || [ ! -f "${DYN_BIN}" ]; then
    echo "build the image first: ./tools/build-reunix-image.sh" >&2
    exit 2
fi

if ! "${READELF}" -l "${DYN_BIN}" 2>/dev/null | grep -q "/usr/lib/ld.so.1"; then
    echo "FAIL kernel-pt-interp: ${DYN_BIN} lacks PT_INTERP /usr/lib/ld.so.1" >&2
    exit 1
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
    printf '/usr/bin/dyntest\n'
    sleep 6
) | timeout 90 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
        -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
        -nic none -vga std -display none -serial stdio -monitor none > "${LOG}" 2>&1 || true

if grep -q "REUNIX_PT_INTERP_OK" "${LOG}"; then
    echo "PASS kernel-pt-interp"
    exit 0
fi

echo "FAIL kernel-pt-interp" >&2
tr -d '\000' < "${LOG}" | tail -40 >&2
exit 1
