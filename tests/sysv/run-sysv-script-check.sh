#!/usr/bin/env bash
# ReUnix project code; not part of original AT&T Unix.
# Parse-check (bash -n) every shell script of the System V / UnixWare 1.0 track:
# tools/sysv/ (including the guest scripts and hybrid launchers) and tests/sysv/.
set -u

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
fail=0
count=0

while IFS= read -r script; do
    count=$((count + 1))
    if ! out="$(bash -n "$script" 2>&1)"; then
        echo "FAIL sysv-scripts-parse: $script" >&2
        printf '%s\n' "$out" >&2
        fail=1
    fi
done < <(find "$ROOT/tools/sysv" "$ROOT/tests/sysv" -type f -name '*.sh' | sort)

if [ "$count" -eq 0 ]; then
    echo "FAIL sysv-scripts-parse: no scripts found" >&2
    exit 1
fi
if [ "$fail" -ne 0 ]; then
    echo "FAIL sysv-scripts-parse"
    exit 1
fi
echo "SYSV_SCRIPTS_PARSE_OK count=$count"
exit 0
