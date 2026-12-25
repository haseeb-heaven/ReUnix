#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Scripted QEMU acceptance test for ReUnix accounts, authentication and sessions.
#
# Boots the real ReUnix image through getty/login on the serial console,
# rejects a wrong password, logs in as reunix/root/guest, verifies the shell
# runs with the right UID/GID, checks account-file protection, changes a
# password with passwd(1), logs out back to the login prompt, and re-logs in
# with the new password.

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

for tool in qemu-system-i386 timeout; do
    if ! command -v "${tool}" >/dev/null 2>&1; then
        echo "BLOCKED auth-acceptance: missing ${tool}" >&2
        exit 2
    fi
done
if [ ! -x "${V7FS}" ]; then
    echo "BLOCKED auth-acceptance: build host tools first (cmake -S . -B build && cmake --build build)" >&2
    exit 2
fi
if [ ! -f "${IMAGE}" ]; then
    echo "BLOCKED auth-acceptance: build the image first (tools/build-reunix-image.sh)" >&2
    exit 2
fi

cp "${IMAGE}" "${WORK_DIR}/test.img"
"${V7FS}" mknod "${WORK_DIR}/test.img" a /dev/sr0 020666 3 0

cat > "${WORK_DIR}/profile" <<'EOF'
PATH=/usr/bin:/bin
export PATH
/etc/mount /dev/hd0e /usr >/dev/null 2>&1
chmod 0600 /etc/shadow >/dev/null 2>&1
mkdir /root >/dev/null 2>&1
chmod 0700 /root >/dev/null 2>&1
mkdir /home >/dev/null 2>&1
chmod 0755 /home >/dev/null 2>&1
mkdir /home/reunix >/dev/null 2>&1
chown reunix /home/reunix >/dev/null 2>&1
chmod 0700 /home/reunix >/dev/null 2>&1
mkdir /home/guest >/dev/null 2>&1
chown guest /home/guest >/dev/null 2>&1
chmod 0700 /home/guest >/dev/null 2>&1
exec /etc/getty console < /dev/sr0 > /dev/sr0 2>&1
EOF
"${V7FS}" put "${WORK_DIR}/test.img" a "${WORK_DIR}/profile" /.profile 0755

LOG="${WORK_DIR}/serial.log"
(
    sleep 12
    printf 'reunix\n'
    sleep 2
    printf 'wrong1\n'
    sleep 2
    printf 'reunix\n'
    sleep 2
    printf 'wrong2\n'
    sleep 2
    printf 'reunix\n'
    sleep 2
    printf 'wrong3\n'
    sleep 3
    printf 'reunix\n'
    sleep 2
    printf 'reunix\n'
    sleep 3
    printf 'id\n'
    sleep 2
    printf 'ls -l /etc/passwd /etc/shadow /bin/login\n'
    sleep 2
    printf 'cat /etc/shadow\n'
    sleep 2
    printf 'echo AUTH_SHADOW_DENIED\n'
    sleep 2
    printf 'echo HACK > /etc/passwd\n'
    sleep 2
    printf 'echo AUTH_PASSWD_PROTECTED\n'
    sleep 2
    printf 'logout\n'
    sleep 4
    printf 'root\n'
    sleep 2
    printf 'root\n'
    sleep 3
    printf 'id\n'
    sleep 2
    printf 'logout\n'
    sleep 4
    printf 'guest\n'
    sleep 2
    printf 'guest\n'
    sleep 3
    printf 'id\n'
    sleep 2
    printf 'passwd\n'
    sleep 2
    printf 'guest\n'
    sleep 2
    printf 'newpass\n'
    sleep 2
    printf 'newpass\n'
    sleep 3
    printf 'echo AUTH_PASSWD_OK\n'
    sleep 2
    printf 'logout\n'
    sleep 4
    printf 'guest\n'
    sleep 2
    printf 'newpass\n'
    sleep 3
    printf 'id\n'
    sleep 2
    printf 'echo AUTH_ACCEPTANCE_PASSED\n'
    sleep 2
    printf 'logout\n'
    sleep 2
) | timeout 130 qemu-system-i386 -M pc -m 1024 -rtc base=utc \
        -drive file="${WORK_DIR}/test.img",format=raw,media=disk \
        -vga std -display none -serial stdio -monitor none > "${LOG}" 2>&1 || true

fail_with_log() {
    echo "FAIL auth-acceptance: $1" >&2
    tr -d '\000' < "${LOG}" | tail -120 >&2
    exit 1
}

require_marker() {
    if ! grep -q "$1" "${LOG}"; then
        fail_with_log "missing serial marker: $1"
    fi
}

require_marker "ReUnix login: "
require_marker "Login incorrect"
wrong_count=$(grep -c "Login incorrect" "${LOG}" || true)
if [ "${wrong_count}" -lt 3 ]; then
    fail_with_log "expected 3 rejected wrong-password attempts, saw ${wrong_count}"
fi
require_marker "uid=1000(reunix) gid=1000(reunix)"
require_marker "uid=0(root) gid=0(wheel)"
require_marker "uid=1001(guest) gid=1001(guest)"
require_marker "rw-r--r-- 1 root"
require_marker "rw------- 1 root"
require_marker "rwxr-xr-x 1 root"
require_marker "cat: can't open /etc/shadow"
require_marker "AUTH_SHADOW_DENIED"
require_marker "/etc/passwd: cannot create"
require_marker "AUTH_PASSWD_PROTECTED"
require_marker "AUTH_PASSWD_OK"
require_marker "AUTH_ACCEPTANCE_PASSED"
if grep -q '\$r1\$' "${LOG}"; then
    fail_with_log "password hash leaked to the serial console"
fi
if grep -q '^HACK:' "${LOG}"; then
    fail_with_log "non-root modified /etc/passwd"
fi
session_ended=$(grep -c "ReUnix login session ended" "${LOG}" || true)
if [ "${session_ended}" -lt 4 ]; then
    fail_with_log "logout did not return to login prompt ${session_ended} times"
fi

echo "PASS auth-acceptance"
exit 0
