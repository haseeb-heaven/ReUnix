#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Account database tests for useradd(1) and userdel(1).

set -eu

BIN_DIR="$1"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "${TMP_DIR}"' EXIT

mkdir -p "${TMP_DIR}/etc" "${TMP_DIR}/home"
printf 'root:x:0:1::/:/bin/sh\n' > "${TMP_DIR}/etc/passwd"
printf 'other::1:\nstaff::50:root,alice\n' > "${TMP_DIR}/etc/group"
REUNIX_ETC="${TMP_DIR}/etc"
REUNIX_HOME="${TMP_DIR}/home"
export REUNIX_ETC REUNIX_HOME

"${BIN_DIR}/useradd" -u 1000 -g 50 alice >/dev/null
grep -q '^alice:x:1000:50::' "${TMP_DIR}/etc/passwd"
grep -q '^alice:!locked:' "${TMP_DIR}/etc/shadow"
[ -d "${TMP_DIR}/home/alice" ]

if "${BIN_DIR}/useradd" alice >/dev/null 2>&1; then
    echo "duplicate user was accepted" >&2
    exit 1
fi
if "${BIN_DIR}/useradd" -u 0 bob >/dev/null 2>&1; then
    echo "duplicate uid was accepted" >&2
    exit 1
fi

"${BIN_DIR}/useradd" bob >/dev/null
grep -q '^bob:' "${TMP_DIR}/etc/passwd"

"${BIN_DIR}/userdel" alice >/dev/null
if grep -q '^alice:' "${TMP_DIR}/etc/passwd"; then
    echo "userdel left the passwd entry" >&2
    exit 1
fi
if grep -q '^alice:' "${TMP_DIR}/etc/shadow"; then
    echo "userdel left the shadow entry" >&2
    exit 1
fi
grep -q '^staff::50:root$' "${TMP_DIR}/etc/group"

if "${BIN_DIR}/userdel" alice >/dev/null 2>&1; then
    echo "userdel accepted a missing user" >&2
    exit 1
fi

if "${BIN_DIR}/useradd" -g 999 carol >/dev/null 2>&1; then
    echo "missing group was accepted" >&2
    exit 1
fi

if "${BIN_DIR}/userdel" root >/dev/null 2>&1; then
    echo "last root account was removed" >&2
    exit 1
fi
grep -q '^root:' "${TMP_DIR}/etc/passwd"

echo "PASS accounts"
