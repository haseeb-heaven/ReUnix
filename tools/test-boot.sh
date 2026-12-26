#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Scripted headless boot test for the ReUnix IA-32 disk image.
# Boots a temporary copy in QEMU, runs shell commands over the serial port,
# and asserts the expected markers from tests/boot/expected-markers.txt.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
VERSION_STR=$(tr -d '[:space:]' < "$ROOT/VERSION")
VERSION_NUM=$(printf '%s' "$VERSION_STR" | sed -n '1s/-[^-]*$//p')
ARTIFACT_ID="$VERSION_NUM"
case "$VERSION_STR" in
    *-v[0-9]*) ARTIFACT_ID="${VERSION_STR##*-}-${VERSION_NUM}" ;;
    *) ;;
esac
IMAGE="$ROOT/build-x86/reunix-${ARTIFACT_ID}-x86.img"
LOG="$ROOT/build-x86/boot-test.log"
MEM="32M"
BOOT_WAIT=10
TIMEOUT=35
NO_BUILD=0
QEMU_BIN="${QEMU:-qemu-system-i386}"
MATERIALS="${REUNIX_MATERIALS:-$ROOT/reunix-materials}"

usage() {
    cat <<EOF
usage: tools/test-boot.sh [options]

  --image PATH      disk image (default: $IMAGE)
  --log PATH        serial log output (default: $LOG)
  --mem SIZE        guest memory (default: $MEM)
  --timeout SECONDS total QEMU runtime bound (default: $TIMEOUT)
  --no-build        never build the image if it is missing
  -h, --help        show this help
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --image) IMAGE="$2"; shift 2 ;;
        --log) LOG="$2"; shift 2 ;;
        --mem) MEM="$2"; shift 2 ;;
        --timeout) TIMEOUT="$2"; shift 2 ;;
        --no-build) NO_BUILD=1; shift ;;
        -h|--help) usage; exit 0 ;;
        *) echo "error: unknown option: $1" >&2; usage >&2; exit 2 ;;
    esac
done

mkdir -p "$(dirname "$LOG")"

skip() {
    printf 'SKIP test-boot: %s\n' "$1" > "$LOG"
    printf 'SKIP test-boot: %s\n' "$1"
    exit 0
}

if ! command -v "$QEMU_BIN" >/dev/null 2>&1; then
    skip "qemu-system-i386 not found (install with: brew install qemu)"
fi

if [ ! -f "$IMAGE" ]; then
    if [ "$NO_BUILD" -eq 0 ] && [ -f "$MATERIALS/extracted/v7x86-vm/v7x86-0.8a-vm/hd0.img" ]; then
        if ! REUNIX_MATERIALS="$MATERIALS" "$ROOT/tools/build-reunix-image.sh" >/dev/null; then
            printf 'FAIL test-boot: image build failed\n' | tee "$LOG" >&2
            exit 1
        fi
    else
        skip "image not found: $IMAGE (run ./tools/build-reunix-image.sh)"
    fi
fi

V7FS="$ROOT/build/v7fs_tool"
if [ ! -x "$V7FS" ]; then
    printf 'FAIL test-boot: missing %s (build host tools first)\n' "$V7FS" | tee "$LOG" >&2
    exit 1
fi
if [ ! -x "$ROOT/tools/build-kernel.sh" ]; then
    printf 'FAIL test-boot: missing build-kernel.sh\n' | tee "$LOG" >&2
    exit 1
fi

WORK=$(mktemp -d)
QPID=""
cleanup() {
    if [ -n "$QPID" ]; then
        kill "$QPID" 2>/dev/null || true
        wait "$QPID" 2>/dev/null || true
    fi
    exec 3>&- 2>/dev/null || true
    rm -rf "$WORK"
}
trap cleanup EXIT INT TERM

cp "$IMAGE" "$WORK/boot.img"

if ! "$V7FS" ls "$WORK/boot.img" a /dev 2>/dev/null | grep -q ' sr0$'; then
    "$V7FS" mknod "$WORK/boot.img" a /dev/sr0 020666 3 0
fi
"$V7FS" put "$WORK/boot.img" a "$ROOT/tests/boot/serial-shell.profile" /.profile 0755

mkfifo "$WORK/serial.in"
: > "$WORK/raw.log"

"$QEMU_BIN" -M pc -m "$MEM" -rtc base=utc \
    -drive "file=$WORK/boot.img,format=raw,media=disk" \
    -vga std -display none -serial stdio -monitor none \
    < "$WORK/serial.in" > "$WORK/raw.log" 2>&1 &
QPID=$!
exec 3>"$WORK/serial.in"

(
    sleep "$BOOT_WAIT"
    while IFS= read -r cmd; do
        printf '%s\n' "$cmd" >&3
        sleep 1
    done < "$ROOT/tests/boot/boot-selftest.txt"
    sleep 3
) >/dev/null 2>&1 &

elapsed=0
while kill -0 "$QPID" 2>/dev/null; do
    if [ "$elapsed" -ge "$TIMEOUT" ]; then
        kill "$QPID" 2>/dev/null || true
        break
    fi
    if [ "$elapsed" -ge $((BOOT_WAIT + 8)) ] && grep -q 'REUNIX_BOOT_OK' "$WORK/raw.log" 2>/dev/null; then
        sleep 2
        kill "$QPID" 2>/dev/null || true
        break
    fi
    sleep 1
    elapsed=$((elapsed + 1))
done
wait "$QPID" 2>/dev/null || true
QPID=""
exec 3>&-

tr -d '\000' < "$WORK/raw.log" > "$LOG"

missing=""
while IFS= read -r marker; do
    [ -n "$marker" ] || continue
    if ! grep -Fq -- "$marker" "$LOG"; then
        missing="${missing}  - ${marker}
"
    fi
done < "$ROOT/tests/boot/expected-markers.txt"

if [ -z "$missing" ]; then
    echo "PASS test-boot: all serial markers found (log: $LOG)"
    exit 0
fi

echo "FAIL test-boot: missing serial markers:" >&2
printf '%s' "$missing" >&2
echo "--- serial log tail ---" >&2
tail -40 "$LOG" >&2
exit 1
