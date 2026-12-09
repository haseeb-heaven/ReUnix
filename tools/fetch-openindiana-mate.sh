#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Sparse-clone OpenIndiana oi-userland MATE, GTK3, GLib, D-Bus, X.Org, and LightDM
# packaging recipes as an architectural/porting reference under gitignored reunix-materials/.
set -eu

ROOT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
DEST_DIR="${ROOT_DIR}/reunix-materials/third_party/openindiana/oi-userland"
REPO_URL="https://github.com/OpenIndiana/oi-userland.git"

SPARSE_PATHS="
components/desktop/mate
components/desktop/gtk3
components/library/glib
components/sysutils/dbus
components/desktop/dconf
components/x11/xserver
components/desktop/lightdm
"

mkdir -p "$(dirname "${DEST_DIR}")"

if [ ! -d "${DEST_DIR}/.git" ]; then
    git clone --depth 1 --filter=blob:none --no-checkout --quiet "${REPO_URL}" "${DEST_DIR}"
fi

git -C "${DEST_DIR}" sparse-checkout init --cone
git -C "${DEST_DIR}" sparse-checkout set ${SPARSE_PATHS}
git -C "${DEST_DIR}" checkout --quiet

sha=$(git -C "${DEST_DIR}" rev-parse HEAD)
echo "OpenIndiana oi-userland HEAD: ${sha}"

for p in ${SPARSE_PATHS}; do
    if [ -d "${DEST_DIR}/${p}" ]; then
        echo "OK   ${p}"
    else
        echo "MISS ${p}"
    fi
done

if [ -d "${DEST_DIR}/components/desktop/mate" ]; then
    echo "MATE packages in oi-userland:"
    ls -1 "${DEST_DIR}/components/desktop/mate"
fi
