#!/usr/bin/env bash
# Stage 5 media fetch helper for the AT&T System V + KDE ceiling track.
# Downloads the newest KDE generations that can plausibly build on SVR4.2
# (Qt 2.3.1 + KDE 2.2.2, and Qt 3.3.8 + KDE 3.5.10 for the ceiling check),
# verifies SHA-256, re-packs the .tar.bz2 sources as .tar.gz, and stages
# split parts for the LEMU TFTP server (which truncates single transfers
# at 8 MiB).  Nothing is written into the ReUnix repository; all payload
# stays in the scratch directory outside the repo.
set -euo pipefail

WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"
S5="${REUNIX_SYSV_STAGE5_DIR:-$WORKDIR/stage5}"
SRC="$S5/src"
TFTP="${UNIXWARE_TFTP_DIR:-$S5/tftp}"
mkdir -p "$SRC" "$TFTP"

sha256_of() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | awk '{print $1}'
    else
        shasum -a 256 "$1" | awk '{print $1}'
    fi
}

fetch() {
    local url="$1" name="$2" sum="$3" dest="$SRC/$2"
    if [ ! -f "$dest" ]; then
        echo "fetching $name"
        curl -sSL -o "$dest" "$url"
    fi
    local got
    got="$(sha256_of "$dest")"
    if [ "$got" != "$sum" ]; then
        echo "SHA-256 mismatch for $name: expected $sum got $got" >&2
        exit 1
    fi
}

fetch "https://download.qt.io/new_archive/qt/2/qt-x11-2.3.1.tar.gz" \
      "qt-x11-2.3.1.tar.gz" "5837a6530edbd135f4ca06abd1922851a3fbda7111fd5b5ca184ca24541a391a"
fetch "https://download.kde.org/Attic/2.2.2/src/kdelibs-2.2.2.tar.bz2" \
      "kdelibs-2.2.2.tar.bz2" "9a30a3ee8c4b8f2440ca53e434ea1b185716581a7ac24d63bb01e21b47ef0dc5"
fetch "https://download.kde.org/Attic/2.2.2/src/kdebase-2.2.2.tar.bz2" \
      "kdebase-2.2.2.tar.bz2" "37d6e52513b89ed72823f66474e054d294699a6b3397c1d50ed768e1e3548452"
fetch "https://download.qt.io/archive/qt/3/qt-x11-free-3.3.8.tar.bz2" \
      "qt-x11-free-3.3.8.tar.bz2" "e8c3f703d00a4e2ab9ba63fd474caa8a9d0aa3d7f1d5451dd162bec9d778a449"
fetch "https://download.kde.org/Attic/3.5.10/src/kdelibs-3.5.10.tar.bz2" \
      "kdelibs-3.5.10.tar.bz2" "617e9cb01c70ed4c1b554b373f55deffbd0e12e2cdfeacd7b3d9409372285c72"
fetch "https://download.kde.org/Attic/3.5.10/src/kdebase-3.5.10.tar.bz2" \
      "kdebase-3.5.10.tar.bz2" "77aa9d8f28c532f2e7a5157a7f4ba8df1001f00fa1cb72cb70b388b3d0e16b61"

# UnixWare 1.0 ships no bzip2; convert KDE/Qt .tar.bz2 archives to .tar.gz on the host.
for f in "$SRC"/*.tar.bz2; do
    gz="${f%.bz2}.gz"
    if [ ! -f "$gz" ] || [ "$f" -nt "$gz" ]; then
        gzip -dc "$f" | gzip -1 > "$gz"
    fi
done

stage_split() {
    local src="$1" prefix="$2"
    rm -f "$TFTP/${prefix}.part."*
    split -b 4000000 "$src" "$TFTP/${prefix}.part."
}
stage_plain() {
    local src="$1"
    cp "$src" "$TFTP/"
}

rm -f "$TFTP"/*.part.* "$TFTP"/qt-x11-2.3.1.tar.gz "$TFTP"/kdelibs-2.2.2.tar.gz \
      "$TFTP"/kdebase-2.2.2.tar.gz "$TFTP"/qt-x11-free-3.3.8.tar.gz \
      "$TFTP"/kdelibs-3.5.10.tar.gz "$TFTP"/kdebase-3.5.10.tar.gz
stage_split "$SRC/qt-x11-2.3.1.tar.gz" qt2
stage_plain "$SRC/kdelibs-2.2.2.tar.gz"
stage_split "$SRC/kdebase-2.2.2.tar.gz" kdebase2
stage_split "$SRC/qt-x11-free-3.3.8.tar.gz" qt3
stage_split "$SRC/kdelibs-3.5.10.tar.gz" kdelibs3
stage_split "$SRC/kdebase-3.5.10.tar.gz" kdebase3

echo "Stage 5 media staged in $TFTP (parts: $(ls "$TFTP"/*.part.* 2>/dev/null | wc -l | tr -d ' '))."
echo "Guest-side scripts: tools/sysv/stage5-guest-qt2.sh, stage5-guest-qt3.sh."
