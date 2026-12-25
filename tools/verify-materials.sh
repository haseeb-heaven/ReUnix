#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Verify the ignored local reunix-materials kit needed to build the boot image.
# With --fetch, download the two documented upstream archives from nordier.com
# into <materials>/upstream and extract the required files.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
MATERIALS="${REUNIX_MATERIALS:-$ROOT/reunix-materials}"
FETCH=0

usage() {
    cat <<EOF
usage: tools/verify-materials.sh [options]

  --materials DIR   materials kit root (default: \$REUNIX_MATERIALS or $ROOT/reunix-materials)
  --fetch           download/extract missing upstream archives (network required)
  -h, --help        show this help

Required extracted files and derived sha256:
  hd0.img  f2aee043d6847008b00330cc72e168ff8e59ada5e2ddfa50808708c0ff7793df
  boot     3a3a3b1c2687dbbd38687c410eb63fc48b9f709d3201c07efd02ebf2310001c8
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --materials) MATERIALS="$2"; shift 2 ;;
        --fetch) FETCH=1; shift ;;
        -h|--help) usage; exit 0 ;;
        *) echo "error: unknown option: $1" >&2; usage >&2; exit 2 ;;
    esac
done

sha_file() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | awk '{print $1}'
    else
        shasum -a 256 "$1" | awk '{print $1}'
    fi
}

VM_ZIP="$MATERIALS/upstream/v7x86-0.8a-vm.zip"
ALL_TAR="$MATERIALS/upstream/v7x86-0.8a-all.tar.xz"
HD0="$MATERIALS/extracted/v7x86-vm/v7x86-0.8a-vm/hd0.img"
BOOT="$MATERIALS/extracted/v7x86-source/source-tree/boot"

VM_ZIP_SHA="2813bdab1def102a268576c681313cefc423b5b0db45926d34ce3ae7c29c7b43"
ALL_TAR_SHA="05236c3635af5cdf1e70bc97b466964fa727e434dd4b80b97d3d85aae84329a7"
HD0_SHA="f2aee043d6847008b00330cc72e168ff8e59ada5e2ddfa50808708c0ff7793df"
BOOT_SHA="3a3a3b1c2687dbbd38687c410eb63fc48b9f709d3201c07efd02ebf2310001c8"

VM_ZIP_URL="https://www.nordier.com/v7x86/releases/v7x86-0.8a-vm.zip"
ALL_TAR_URL="https://www.nordier.com/v7x86/v7x86-0.8a-all.tar.xz"

fail() {
    echo "FAIL materials: $1" >&2
    exit 1
}

is_valid() {
    file="$1"
    want="$2"
    [ -f "$file" ] || return 1
    [ "$(sha_file "$file")" = "$want" ]
}

check_file() {
    file="$1"
    want="$2"
    label="$3"
    [ -f "$file" ] || return 1
    got=$(sha_file "$file")
    if [ "$got" != "$want" ]; then
        echo "FAIL materials: checksum mismatch for $label" >&2
        echo "  file: $file" >&2
        echo "  want: $want" >&2
        echo "  got:  $got" >&2
        exit 1
    fi
    echo "OK $label $got"
    return 0
}

fetch_archive() {
    url="$1"
    dest="$2"
    want="$3"
    label="$4"
    if is_valid "$dest" "$want"; then
        echo "OK $label $(sha_file "$dest")"
        return 0
    fi
    [ "$FETCH" -eq 1 ] || return 1
    command -v curl >/dev/null 2>&1 || fail "curl is required for --fetch"
    mkdir -p "$(dirname "$dest")"
    echo "fetching $label from $url"
    curl -fL --output "$dest.part" "$url" || fail "download failed: $url"
    mv -f "$dest.part" "$dest"
    check_file "$dest" "$want" "$label" || fail "downloaded $label failed checksum"
}

if [ ! -d "$MATERIALS" ]; then
    if [ "$FETCH" -eq 1 ]; then
        mkdir -p "$MATERIALS"
    else
        fail "materials directory not found: $MATERIALS (set REUNIX_MATERIALS or pass --materials)"
    fi
fi

if [ "$FETCH" -eq 1 ]; then
    fetch_archive "$VM_ZIP_URL" "$VM_ZIP" "$VM_ZIP_SHA" "upstream/v7x86-0.8a-vm.zip"
    fetch_archive "$ALL_TAR_URL" "$ALL_TAR" "$ALL_TAR_SHA" "upstream/v7x86-0.8a-all.tar.xz"

    if ! is_valid "$HD0" "$HD0_SHA"; then
        command -v unzip >/dev/null 2>&1 || fail "unzip is required for --fetch"
        mkdir -p "$(dirname "$HD0")"
        unzip -p "$VM_ZIP" v7x86-0.8a-vm/hd0.img > "$HD0.part" || fail "cannot extract hd0.img"
        mv -f "$HD0.part" "$HD0"
    fi
    if ! is_valid "$BOOT" "$BOOT_SHA"; then
        mkdir -p "$(dirname "$BOOT")"
        tar -xJf "$ALL_TAR" -O v7x86-0.8a-all/releases/v7x86-0.8a.tar.bz2 2>/dev/null \
            | tar -xjf - -O boot > "$BOOT.part" || fail "cannot extract boot"
        mv -f "$BOOT.part" "$BOOT"
    fi
else
    if [ -f "$VM_ZIP" ]; then
        check_file "$VM_ZIP" "$VM_ZIP_SHA" "upstream/v7x86-0.8a-vm.zip" || true
    fi
    if [ -f "$ALL_TAR" ]; then
        check_file "$ALL_TAR" "$ALL_TAR_SHA" "upstream/v7x86-0.8a-all.tar.xz" || true
    fi
fi

check_file "$HD0" "$HD0_SHA" "extracted hd0.img" || fail "missing $HD0 (run with --fetch)"
check_file "$BOOT" "$BOOT_SHA" "extracted boot" || fail "missing $BOOT (run with --fetch)"

echo "Materials OK: $MATERIALS"
