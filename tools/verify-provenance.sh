#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Verifies separated TUHS V7 and V7/x86 provenance manifests and fails on
# checksum mismatches, missing files, or untracked files in historical trees.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT_DIR"

if command -v sha256sum >/dev/null 2>&1; then
    SHA_CHECK="sha256sum -c --quiet"
elif command -v shasum >/dev/null 2>&1; then
    SHA_CHECK="shasum -a 256 -q -c"
else
    echo "error: neither sha256sum nor shasum is installed" >&2
    exit 1
fi

echo "Checking TUHS Research Unix V7 unmodified manifest..."
$SHA_CHECK vendor/unix-v7/TUHS_V7_ONLY.sha256

echo "Checking Robert Nordier V7/x86 port manifest..."
$SHA_CHECK vendor/v7x86/MANIFEST.sha256

echo "Checking combined historical baseline manifest..."
$SHA_CHECK vendor/unix-v7/MANIFEST.sha256

tuhs_count=$(wc -l < vendor/unix-v7/TUHS_V7_ONLY.sha256 | tr -d ' ')
x86_count=$(wc -l < vendor/v7x86/MANIFEST.sha256 | tr -d ' ')
total_count=$(wc -l < vendor/unix-v7/MANIFEST.sha256 | tr -d ' ')

if [ "$((tuhs_count + x86_count))" -ne "$total_count" ]; then
    echo "error: manifest count mismatch ($tuhs_count + $x86_count != $total_count)" >&2
    exit 1
fi

expected_list=$(mktemp)
actual_list=$(mktemp)
trap 'rm -f "$expected_list" "$actual_list"' EXIT

awk '{print $2}' vendor/unix-v7/MANIFEST.sha256 | sort > "$expected_list"
find kernel userland utils shell -path userland/v10 -prune -o -type f -name 'NOTICE.md' -prune -o -type f -print | sort > "$actual_list"

diff_output=$(comm -3 "$expected_list" "$actual_list" || true)
if [ -n "$diff_output" ]; then
    echo "error: untracked or missing files in historical directories:" >&2
    echo "$diff_output" >&2
    exit 1
fi

echo "Provenance OK: $tuhs_count TUHS V7 + $x86_count V7/x86 = $total_count historical files verified."
