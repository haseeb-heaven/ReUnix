#!/usr/bin/env bash
# Stage 3 media fetch/prepare helper for the AT&T System V + KDE track.
# Downloads source archives to a scratch directory outside the repository,
# verifies SHA-256, and stages small/bounded tarballs for the QEMU guest
# TFTP server.  No downloaded media is written into the ReUnix repository.
set -euo pipefail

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

fetch "https://gcc.gnu.org/pub/gcc/releases/gcc-2.95.3/gcc-2.95.3.tar.gz" \
      "gcc-2.95.3.tar.gz" "2a950e220c2f64c4abf781be3bb6d4c472ef8b3685873e77061788df85c6d5da"
fetch "https://ftp.gnu.org/gnu/binutils/binutils-2.9.1.tar.gz" \
      "binutils-2.9.1.tar.gz" "58d01daa576d8779e064922171276795f00ff1388b1b0f87aa1a00eb0da6c6bb"
fetch "https://sourceforge.net/projects/sources-kde-1-1-2-classic/files/qt-1.44.tar.gz/download" \
      "qt-1.44.tar.gz" "fb5851098a0ab0d6b1d2c18ef834453943bebda7169b583f0cdd4c41d139ff4d"
fetch "https://xorg.freedesktop.org/archive/X11R5/mit-1.tar.Z" \
      "X11R5-mit-1.tar.Z" "3a0615cce0ca0c4542ed513cad66335f293709341c24b7cd2f79f54371e98f9d"
fetch "https://xorg.freedesktop.org/archive/X11R5/contrib-2.tar.Z" \
      "X11R5-contrib-2.tar.Z" "95cd625e9e6ac077c805ba54cb5e4ad69e40c5ba38f200b96256160f8c68497a"
fetch "https://sourceforge.net/projects/sources-kde-1-1-2-classic/files/kdelibs-1.1.2.tar.gz/download" \
      "kdelibs-1.1.2.tar.gz" "3667cecd972e122442b42d66d2923d4e9cf85451670940fa9a7535d8833b34c8"
fetch "https://sourceforge.net/projects/sources-kde-1-1-2-classic/files/kdebase-1.1.2.tar.gz/download" \
      "kdebase-1.1.2.tar.gz" "441d181dd3199f2be13513ffaa4224b3881613edc062b489089cfe424a927c32"
fetch "https://sourceforge.net/projects/sources-kde-1-1-2-classic/files/kdesupport-1.1.2.tar.gz/download" \
      "kdesupport-1.1.2.tar.gz" "f378874af610ecbc5dbef5c6494dec2fc4449b306030adadc64813468d8df455"

# Prepare X11 headers (X11R5 Xaw/Xmu, shape.h, XShm.h) and Xpm 3.0c source.
rm -rf "$WORKDIR/x11stage" "$WORKDIR/x11unpack"
mkdir -p "$WORKDIR/x11unpack/mit" "$WORKDIR/x11unpack/contrib" "$WORKDIR/x11stage/usr/X/include/X11/Xaw" \
         "$WORKDIR/x11stage/usr/X/include/X11/Xmu" "$WORKDIR/x11stage/usr/X/include/X11/extensions"
gzip -dc "$WORKDIR/srcarch/X11R5-mit-1.tar.Z" | tar xf - -C "$WORKDIR/x11unpack/mit"
gzip -dc "$WORKDIR/srcarch/X11R5-contrib-2.tar.Z" | tar xf - -C "$WORKDIR/x11unpack/contrib" contrib/lib/xpm
cp "$WORKDIR/x11unpack/mit"/mit/lib/Xaw/*.h "$WORKDIR/x11stage/usr/X/include/X11/Xaw/"
cp "$WORKDIR/x11unpack/mit"/mit/lib/Xmu/*.h "$WORKDIR/x11stage/usr/X/include/X11/Xmu/"
cp "$WORKDIR/x11unpack/mit"/mit/extensions/include/shape.h \
   "$WORKDIR/x11unpack/mit"/mit/extensions/include/XShm.h \
   "$WORKDIR/x11stage/usr/X/include/X11/extensions/"
cp "$WORKDIR/x11unpack/contrib/contrib/lib/xpm/xpm.h" "$WORKDIR/x11stage/usr/X/include/X11/xpm.h"
COPYFILE_DISABLE=1 tar --format=ustar -czf "$TFTP/x11headers.tar.gz" -C "$WORKDIR/x11stage" usr
COPYFILE_DISABLE=1 tar --format=ustar -czf "$TFTP/xpm-3.0c.tar.gz" -C "$WORKDIR/x11unpack/contrib/contrib/lib" xpm

# The LEMU built-in TFTP server truncates files at 8 MiB; split larger files.
split_and_copy() {
    local src="$1" prefix="$2"
    rm -f "$TFTP/${prefix}.part."*
    cp "$WORKDIR/srcarch/$src" "$TFTP/$src"
    if [ "$(wc -c < "$WORKDIR/srcarch/$src")" -gt 7000000 ]; then
        rm -f "$TFTP/$src"
        split -b 4000000 "$WORKDIR/srcarch/$src" "$TFTP/${prefix}.part."
    fi
}
split_and_copy gcc-2.95.3.tar.gz gcc
split_and_copy binutils-2.9.1.tar.gz binutils
cp "$WORKDIR/srcarch/qt-1.44.tar.gz" "$TFTP/"
cp "$WORKDIR/srcarch/kdelibs-1.1.2.tar.gz" "$TFTP/"
cp "$WORKDIR/srcarch/kdesupport-1.1.2.tar.gz" "$TFTP/"
split_and_copy kdebase-1.1.2.tar.gz kdebase

cat <<EOF
Stage 3 media staged in $TFTP.
Start the guest with:
  UNIXWARE_TFTP_DIR=$TFTP UNIXWARE_EXTRA_DISK=$WORKDIR/uxw-work.qcow2 \\
    tools/sysv/run-unixware10.sh
and run the guest-side scripts from tools/sysv/stage3-guest-*.sh.
EOF
