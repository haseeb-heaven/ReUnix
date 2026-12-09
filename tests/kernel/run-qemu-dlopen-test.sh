#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Verify native IA-32 ELF32 ET_DYN shared-library loading (dlopen/dlsym) in QEMU.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION_NUM="$(sed -n '1s/-[^-]*$//p' "${ROOT_DIR}/VERSION" | tr -d '[:space:]')"
IMAGE="${ROOT_DIR}/build-x86/reunix-${VERSION_NUM}-x86.img"
SO_BIN="${ROOT_DIR}/build-x86/libutest.so"
V7FS="${ROOT_DIR}/build/v7fs_tool"
WORK_DIR="$(mktemp -d)"

cleanup() {
    rm -rf "${WORK_DIR}"
}
trap cleanup EXIT

for tool in qemu-system-i386 od; do
    if ! command -v "${tool}" >/dev/null 2>&1; then
        echo "missing ${tool}" >&2
        exit 2
    fi
done

if [ ! -f "${IMAGE}" ] || [ ! -f "${SO_BIN}" ]; then
    echo "build the image first: ./tools/build-reunix-image.sh" >&2
    exit 2
fi

MAGIC="$(od -An -tx1 -N4 "${SO_BIN}" | tr -s ' ' | sed 's/^ //; s/ $//')"
ETYPE="$(od -An -tx1 -j16 -N2 "${SO_BIN}" | tr -s ' ' | sed 's/^ //; s/ $//')"
if [ "${MAGIC}" != "7f 45 4c 46" ] || [ "${ETYPE}" != "03 00" ]; then
    echo "FAIL kernel-elf-dlopen: ${SO_BIN} is not ELF32 ET_DYN (magic=${MAGIC}, type=${ETYPE})" >&2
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
    printf '/usr/bin/dltest\n'
    sleep 6
) | timeout 90 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
        -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
        -vga std -display none -serial stdio -monitor none > "${LOG}" 2>&1 || true

if grep -q "REUNIX_ELF_DLOPEN_OK" "${LOG}"; then
    echo "PASS kernel-elf-dlopen"
    exit 0
fi

echo "FAIL kernel-elf-dlopen" >&2
tr -d '\000' < "${LOG}" | tail -40 >&2
exit 1
