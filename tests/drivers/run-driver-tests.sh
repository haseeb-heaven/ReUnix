#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Run every driver-level QEMU test under tests/drivers/.
#
# Usage: sh tests/drivers/run-driver-tests.sh [name ...]
# Exit status: 0 when no test FAILed (BLOCKED is not a failure).
set -u

ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
pass=0
fail=0
blocked=0

for script in "${ROOT_DIR}"/tests/drivers/run-qemu-drv-*.sh; do
    [ -f "${script}" ] || continue
    name="$(basename "${script}" .sh)"
    name="${name#run-qemu-drv-}"
    if [ "$#" -gt 0 ]; then
        wanted=0
        for arg in "$@"; do
            [ "${arg}" = "${name}" ] && wanted=1
        done
        [ "${wanted}" -eq 1 ] || continue
    fi
    out="$(sh "${script}" 2>&1)"
    rc=$?
    if [ "${rc}" -eq 0 ]; then
        printf 'PASS        %-10s %s\n' "${name}" "${out}"
        pass=$((pass + 1))
    elif [ "${rc}" -eq 2 ]; then
        printf 'BLOCKED     %-10s %s\n' "${name}" "$(printf '%s' "${out}" | tail -1)"
        blocked=$((blocked + 1))
    else
        printf 'FAIL        %-10s %s\n' "${name}" "$(printf '%s' "${out}" | tail -1)"
        fail=$((fail + 1))
    fi
done

echo "== drivers summary =="
printf 'PASS=%d FAIL=%d BLOCKED=%d\n' "${pass}" "${fail}" "${blocked}"
[ "${fail}" -eq 0 ]
