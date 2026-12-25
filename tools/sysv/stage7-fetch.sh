#!/usr/bin/env bash
# Stage 7 media fetch/stage helper for the AT&T System V + KDE ceiling retry.
# Reuses the verified Stage 5 sources (Qt 2.3.1, kdelibs/kdebase 2.2.2,
# Qt 3.3.8, kdelibs/kdebase 3.5.10), repacks .tar.bz2 as .tar.gz where the
# UnixWare 1.0 guest has no bzip2, and splits anything over 8 MiB into 4 MiB
# TFTP parts (the LEMU TFTP server truncates larger single transfers).
# All media stays outside the repository in ~/.capy/work/sysv/.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"
S5="${REUNIX_SYSV_STAGE5_DIR:-$WORKDIR/stage5}"
S7="${REUNIX_SYSV_STAGE7_DIR:-$WORKDIR/stage7}"
SRC="$S5/src"
TFTP="${UNIXWARE_STAGE7_TFTP:-$S7/tftproot}"
mkdir -p "$TFTP"

if [ ! -f "$SRC/qt-x11-2.3.1.tar.gz" ]; then
    echo "run tools/sysv/stage5-fetch.sh first (missing $SRC/qt-x11-2.3.1.tar.gz)" >&2
    exit 1
fi

# Repack bzip2 sources as gzip (guest has no bzip2).
for b in kdelibs-2.2.2.tar.bz2 kdebase-2.2.2.tar.bz2 qt-x11-free-3.3.8.tar.bz2 \
         kdelibs-3.5.10.tar.bz2 kdebase-3.5.10.tar.bz2; do
    if [ -f "$SRC/$b" ]; then
        gz="$SRC/${b%.bz2}.gz"
        if [ ! -f "$gz" ] || [ "$SRC/$b" -nt "$gz" ]; then
            gzip -dc "$SRC/$b" | gzip -1 > "$gz"
        fi
    fi
done

stage_split() {
    local src="$1" prefix="$2"
    rm -f "$TFTP/${prefix}.part."*
    split -b 4000000 "$src" "$TFTP/${prefix}.part."
}

stage_split "$SRC/qt-x11-2.3.1.tar.gz" qt2
stage_split "$SRC/kdelibs-2.2.2.tar.gz" kdelibs2
stage_split "$SRC/kdebase-2.2.2.tar.gz" kdebase2
stage_split "$SRC/qt-x11-free-3.3.8.tar.gz" qt3
[ -f "$SRC/kdelibs-3.5.10.tar.gz" ] && stage_split "$SRC/kdelibs-3.5.10.tar.gz" kdelibs3
[ -f "$SRC/kdebase-3.5.10.tar.gz" ] && stage_split "$SRC/kdebase-3.5.10.tar.gz" kdebase3

# Qt 2.3.1's bundled zlib (the guest has no zlib) and the guest-side scripts.
rm -f "$TFTP/zlib-qt2.tar.gz"
if [ -d "$WORKDIR/stage5/src/qt2src/qt-2.3.1/src/3rdparty/zlib" ]; then
    tar czf "$TFTP/zlib-qt2.tar.gz" -C "$WORKDIR/stage5/src/qt2src/qt-2.3.1/src/3rdparty" zlib
fi
for f in "$HERE"/stage7-guest-*.sh; do
    [ -f "$f" ] && cp "$f" "$TFTP/$(basename "$f")"
done

echo "Stage 7 media staged in $TFTP (parts: $(ls "$TFTP"/*.part.* 2>/dev/null | wc -l | tr -d ' '))."
