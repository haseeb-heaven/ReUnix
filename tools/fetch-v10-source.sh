#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Fetch the pinned Research Unix V10 snapshot used as the V10 userland
# reference. The snapshot is intentionally kept out of Git (134 MB v10/
# tree, uncertain licensing); only this script and its pin are tracked.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
DEST="${ROOT_DIR}/reunix-materials/upstream/research-unix-v10"
REPO="https://github.com/Alhadis/Research-Unix-v10"
PIN="59b9cdae24725c9832d4ff615cf22507d26796f3"

if [ -d "${DEST}/.git" ]; then
    CURRENT="$(git -C "${DEST}" rev-parse HEAD)"
    if [ "${CURRENT}" = "${PIN}" ]; then
        echo "V10 snapshot already at ${PIN}"
        exit 0
    fi
    echo "Updating V10 snapshot ${CURRENT} -> ${PIN}" >&2
    git -C "${DEST}" fetch --depth 1 origin "${PIN}"
    git -C "${DEST}" checkout --detach "${PIN}"
else
    mkdir -p "$(dirname "${DEST}")"
    git clone "${REPO}" "${DEST}"
    git -C "${DEST}" checkout --detach "${PIN}"
fi
echo "V10 snapshot at ${DEST} (${PIN})"
