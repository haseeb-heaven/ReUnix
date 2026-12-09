#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Fetch official upstream MATE Desktop repositories from https://github.com/mate-desktop
set -eu

ROOT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
DEST_DIR="${ROOT_DIR}/reunix-materials/third_party/mate"
OLD_DIR="${ROOT_DIR}/reunix-materials/third_party"

mkdir -p "${DEST_DIR}"

REPOS="
mate-common
mate-desktop
mate-menus
mate-panel
marco
mate-session-manager
mate-control-center
mate-settings-daemon
caja
pluma
mate-terminal
mate-system-monitor
eom
atril
engrampa
mate-calc
mate-utils
mozo
"

for repo in ${REPOS}; do
    target="${DEST_DIR}/${repo}"
    if [ ! -d "${target}/.git" ] && [ -d "${OLD_DIR}/${repo}/.git" ]; then
        mv "${OLD_DIR}/${repo}" "${target}"
    fi
    if [ ! -d "${target}/.git" ]; then
        git clone --depth 1 --quiet "https://github.com/mate-desktop/${repo}.git" "${target}"
    fi
    sha=$(git -C "${target}" rev-parse HEAD)
    licenses=""
    for lf in COPYING COPYING.LIB COPYING.GPL COPYING.LGPL LICENSE; do
        if [ -f "${target}/${lf}" ]; then
            if [ -n "${licenses}" ]; then
                licenses="${licenses},${lf}"
            else
                licenses="${lf}"
            fi
        fi
    done
    if [ -z "${licenses}" ]; then
        licenses="none"
    fi
    printf "%-22s %s %s\n" "${repo}" "${sha}" "${licenses}"
done
