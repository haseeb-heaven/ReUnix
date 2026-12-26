#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Package the IA-32 ReUnix disk image into a bootable El Torito ISO -> build-x86/reunix-<version>-x86.iso.

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
VERSION_STR="$(tr -d '[:space:]' < "${ROOT_DIR}/VERSION")"
VERSION_NUM="$(printf '%s' "${VERSION_STR}" | sed -n '1s/-[^-]*$//p')"
ARTIFACT_ID="${VERSION_NUM}"
case "${VERSION_STR}" in
    *-v[0-9]*) ARTIFACT_ID="${VERSION_STR##*-}-${VERSION_NUM}" ;;
    *) ;;
esac
VOL_TAG="$(printf "%s" "${ARTIFACT_ID}" | tr -d '.')"
OUT_DIR="${ROOT_DIR}/build-x86"
IMG_NAME="reunix-${ARTIFACT_ID}-x86.img"
IMG_PATH="${OUT_DIR}/${IMG_NAME}"
ISO_PATH="${OUT_DIR}/reunix-${ARTIFACT_ID}-x86.iso"
STAGE_DIR="$(mktemp -d)"

cleanup() {
    rm -rf "${STAGE_DIR}"
}
trap cleanup EXIT

if ! command -v xorriso >/dev/null 2>&1; then
    echo "Missing xorriso (install with: brew install xorriso)" >&2
    exit 1
fi

if [ ! -f "${IMG_PATH}" ]; then
    "${ROOT_DIR}/tools/build-reunix-image.sh"
fi

cp "${IMG_PATH}" "${STAGE_DIR}/${IMG_NAME}"
cat > "${STAGE_DIR}/README.TXT" << EOF
ReUnix Original ${VERSION_NUM} (IA-32 ReUnix kernel + Research Unix V10 userland + UDE)
Historical Research Unix V7/V10 foundation by Dennis M. Ritchie, Ken Thompson and team.
ReUnix kernel, UDE desktop, V10 userland integration, and IA-32 drivers by the ReUnix project.

Bootable disk image: ${IMG_NAME}
EOF

rm -f "${ISO_PATH}"
xorriso -as mkisofs \
    -R -J \
    -V "REUNIX${VOL_TAG}" \
    -b "${IMG_NAME}" \
    -hard-disk-boot \
    -c boot.catalog \
    -o "${ISO_PATH}" \
    "${STAGE_DIR}"

echo "Built bootable ISO: ${ISO_PATH}"
ls -lh "${ISO_PATH}"
