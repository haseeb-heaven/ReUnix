#!/usr/bin/env bash
# Stage 6 media fetch/prepare helper for the pure-C desktop track
# (GTK 1.2 + Xfce 3.8 on AT&T UnixWare 1.0). Sources stay outside the repo.
set -euo pipefail

WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"
TFTP="${UNIXWARE_TFTP_DIR:-$WORKDIR/tftproot}"
SCRIPTS_DIR="$(cd "$(dirname "$0")" && pwd)"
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
        curl -sSLf -o "$dest" "$url"
    fi
    local got
    got="$(sha256_of "$dest")"
    if [ "$got" != "$sum" ]; then
        echo "SHA-256 mismatch for $name: expected $sum got $got" >&2
        exit 1
    fi
}

fetch "https://download.gnome.org/sources/glib/1.2/glib-1.2.10.tar.gz" \
      "glib-1.2.10.tar.gz" "6e1ce7eedae713b11db82f11434d455d8a1379f783a79812cd2e05fc024a8d9f"
fetch "https://download.gnome.org/sources/gtk+/1.2/gtk+-1.2.10.tar.gz" \
      "gtk+-1.2.10.tar.gz" "3fb843ea671c89b909fd145fa09fd2276af3312e58cbab29ed1c93b462108c34"
fetch "https://www.x.org/releases/individual/lib/libXpm-3.5.10.tar.gz" \
      "libXpm-3.5.10.tar.gz" "f73f06928a140fd2090c439d1d55c6682095044495af6bf886f8e66cf21baee5"
fetch "https://ftp.osuosl.org/pub/slackware/slackware-9.0/source/xap/xfce/xfce-3.8.18.tar.bz2" \
      "xfce-3.8.18.tar.bz2" "1b1767550449fc1ec23275c8cc51f8928a056ed0db994c30039aeaca332f97b7"

# Guest has gzip/tar but no bunzip2: repack Xfce as .tar.gz for TFTP delivery.
bzip2 -dc "$WORKDIR/srcarch/xfce-3.8.18.tar.bz2" | gzip -c > "$TFTP/xfce-3.8.18.tar.gz"
cp "$WORKDIR/srcarch/glib-1.2.10.tar.gz" "$TFTP/"
cp "$WORKDIR/srcarch/gtk+-1.2.10.tar.gz" "$TFTP/"
cp "$WORKDIR/srcarch/libXpm-3.5.10.tar.gz" "$TFTP/"
cp "$SCRIPTS_DIR/stage6-compat6.c" "$TFTP/compat6.c"
cp "$SCRIPTS_DIR/stage6-guest-cde.sh" "$TFTP/stage6-guest-cde.sh"
cp "$SCRIPTS_DIR/stage6-cde-session.sh" "$TFTP/stage6-cde-session.sh"

cat <<EOF
Stage 6 media staged in $TFTP.
Start the guest with:
  REUNIX_UNIXWARE_DIR=\$HOME/.capy/work/sysv/uxdir \\
  UNIXWARE_TFTP_DIR=$TFTP UNIXWARE_RAM=128 tools/sysv/run-unixware10.sh
and run stage6-guest-cde.sh in the guest, then stage6-cde-session.sh.
EOF
