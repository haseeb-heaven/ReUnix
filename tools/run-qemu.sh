#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Launch the ReUnix IA-32 disk image in QEMU.
#
# Profiles:
#   normal   - graphical display (cocoa on macOS), serial captured to a file
#   headless - no display, serial captured to a file
#   debug    - headless plus QEMU cpu/interrupt trace and guest error logging
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
VERSION_STR=$(tr -d '[:space:]' < "$ROOT/VERSION")
VERSION_NUM=$(printf '%s' "$VERSION_STR" | sed -n '1s/-[^-]*$//p')
ARTIFACT_ID="$VERSION_NUM"
case "$VERSION_STR" in
    *-v[0-9]*) ARTIFACT_ID="${VERSION_STR##*-}-${VERSION_NUM}" ;;
    *) ;;
esac
PROFILE="normal"
IMAGE="$ROOT/build-x86/reunix-${ARTIFACT_ID}-x86.img"
MEM="32M"
SERIAL_LOG="$ROOT/build-x86/qemu-serial.log"
DEBUG_LOG="$ROOT/build-x86/qemu-debug.log"
TIMEOUT=""
QEMU_BIN="${QEMU:-qemu-system-i386}"

usage() {
    cat <<EOF
usage: tools/run-qemu.sh [options]

  --profile normal|headless|debug   launch profile (default: normal)
  --image PATH                      disk image (default: $IMAGE)
  --mem SIZE                        guest memory (default: $MEM)
  --serial-log PATH                 serial capture path (default: $SERIAL_LOG)
  --debug-log PATH                  QEMU trace path for debug profile
  --timeout SECONDS                 kill QEMU after SECONDS (optional)
  -h, --help                        show this help
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --profile) PROFILE="$2"; shift 2 ;;
        --image) IMAGE="$2"; shift 2 ;;
        --mem) MEM="$2"; shift 2 ;;
        --serial-log) SERIAL_LOG="$2"; shift 2 ;;
        --debug-log) DEBUG_LOG="$2"; shift 2 ;;
        --timeout) TIMEOUT="$2"; shift 2 ;;
        -h|--help) usage; exit 0 ;;
        *) echo "error: unknown option: $1" >&2; usage >&2; exit 2 ;;
    esac
done

case "$PROFILE" in
    normal|headless|debug) ;;
    *) echo "error: unknown profile: $PROFILE" >&2; exit 2 ;;
esac

if ! command -v "$QEMU_BIN" >/dev/null 2>&1; then
    echo "error: $QEMU_BIN not found (install with: brew install qemu)" >&2
    exit 1
fi
if [ ! -f "$IMAGE" ]; then
    echo "error: image not found: $IMAGE (build with: ./tools/build-reunix-image.sh)" >&2
    exit 1
fi

mkdir -p "$(dirname "$SERIAL_LOG")"
rm -f "$SERIAL_LOG"

set -- "$QEMU_BIN" -M pc -m "$MEM" -rtc base=utc \
    -drive "file=$IMAGE,format=raw,media=disk" -vga std

case "$PROFILE" in
    normal)
        set -- "$@" -display cocoa,zoom-to-fit=on \
            -serial "file:$SERIAL_LOG" -monitor none ;;
    headless)
        set -- "$@" -display none -serial "file:$SERIAL_LOG" -monitor none ;;
    debug)
        mkdir -p "$(dirname "$DEBUG_LOG")"
        rm -f "$DEBUG_LOG"
        set -- "$@" -display none -serial "file:$SERIAL_LOG" -monitor none \
            -d int,cpu_reset,guest_errors -D "$DEBUG_LOG" -no-reboot ;;
esac

echo "profile: $PROFILE"
echo "image:   $IMAGE"
echo "memory:  $MEM"
echo "serial:  $SERIAL_LOG"
if [ "$PROFILE" = "debug" ]; then
    echo "trace:   $DEBUG_LOG"
fi
if [ -n "$TIMEOUT" ]; then
    exec timeout "$TIMEOUT" "$@"
fi
exec "$@"
