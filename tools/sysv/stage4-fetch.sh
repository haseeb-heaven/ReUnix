#!/usr/bin/env bash
# Stage 4 media fetch/prepare helper for the AT&T System V + KDE track.
# Runs the Stage 3 fetch (gcc, binutils, Qt, X11R5, kdesupport/kdelibs/kdebase)
# and adds the Stage 4 inputs (kdeutils 1.1.2 and X11R5 libXau).  All media
# stays outside the repository under ~/.capy/work/sysv/.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"
TFTP="${UNIXWARE_TFTP_DIR:-$WORKDIR/tftproot}"
mkdir -p "$WORKDIR/srcarch" "$TFTP"

sha256_of() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | awk '{print $1}'
    else
        shasum -a 256 "$1" | awk '{print $1}'
    fi
}

"$HERE/stage3-fetch.sh"

fetch() {
    local url="$1" name="$2" sum="$3" dest="$WORKDIR/srcarch/$2"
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

fetch "https://sourceforge.net/projects/sources-kde-1-1-2-classic/files/kdeutils-1.1.2.tar.gz/download" \
      "kdeutils-1.1.2.tar.gz" "7ddf2f976df123df98ed11dc472eac8228ba745d0cf08f5175d246e545c3c2eb"
cp "$WORKDIR/srcarch/kdeutils-1.1.2.tar.gz" "$TFTP/"

# libXau is not shipped in UnixWare 1.0's X11R5 libraries, but kdm links it.
# Package the MIT X11R5 lib/Xau sources prepared by stage3-fetch.
XAUSRC=""
for d in "$WORKDIR/x11unpack/mit/mit/lib/Xau" "$WORKDIR/x11r5/mit-1/mit/lib/Xau"; do
    if [ -d "$d" ]; then XAUSRC="$d"; break; fi
done
if [ -z "$XAUSRC" ]; then
    echo "X11R5 Xau source tree not found under $WORKDIR" >&2
    exit 1
fi
COPYFILE_DISABLE=1 tar --format=ustar -czf "$TFTP/xau-r5.tar.gz" -C "$(dirname "$XAUSRC")" Xau

# Stage the guest-side scripts individually over TFTP (the base image's BSD
# tar rejects the ustar archive layout; plain TFTP files are reliable).
rm -f "$TFTP/guest-scripts.tar.gz"
for f in "$HERE"/stage3-guest-*.sh "$HERE"/stage4-guest-*.sh; do
    [ -f "$f" ] && cp "$f" "$TFTP/$(basename "$f")"
done

cat <<EOF
Stage 4 media staged in $TFTP.
  guest scripts: $TFTP/guest-scripts.tar.gz
The one-command desktop pipeline is:
  tools/sysv/kde-desktop.sh
EOF
