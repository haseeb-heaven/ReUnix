#!/bin/sh
# ReUnix project code; not part of original AT&T Bell Labs Unix V7.
# Build the Microwindows-on-UDE prototype for the IA-32 V7 target.
# Requires build-x86/user-obj from tools/build-ude.sh and the pinned
# Microwindows tree in reunix-materials.
set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
MWDIR="$ROOT/reunix-materials/third_party/microwindows"
OUT="$ROOT/build-x86"
OBJ="$OUT/mw-demo-obj"
CC="${CC:-clang}"
LD="${LD:-ld.lld}"
ELF2AOUT="$ROOT/build/elf2aout"

if [ ! -d "$MWDIR/src/include" ]; then
    echo "Missing pinned Microwindows source at $MWDIR" >&2
    exit 1
fi
if [ ! -x "$ELF2AOUT" ]; then
    echo "Missing $ELF2AOUT (build host tools first)" >&2
    exit 1
fi

CFLAGS="-target i386-unknown-none-elf -march=i386 -m32 -std=c11 -Os -ffreestanding \
-fno-builtin -fno-stack-protector -fno-pic -fno-pie -nostdinc \
-I$ROOT/os/user/include -I$ROOT/gui/ude/v7compat -I$ROOT/gui/ude/include \
-I$ROOT/include -I$MWDIR/src/include \
-DUNIX=1 -DREUNIX=1 -DMWPIXEL_FORMAT=MWPF_TRUECOLORARGB \
-DSCREEN_WIDTH=1280 -DSCREEN_HEIGHT=720 -DLINK_APP_INTO_SERVER=1 \
-DNONETWORK=1 -DNANOWM=0 -DTHREADSAFE=0"

mkdir -p "$OBJ"
for src in tests/ude/test_microwindows.c tests/ude/test_harness.c gui/ude/mw_ude.c \
           gui/ude/v7compat.c gui/ude/fb.c gui/ude/font.c os/user/v7_libc.c; do
    obj="$OBJ/$(echo "$src" | tr '/' '_').o"
    # shellcheck disable=SC2086
    $CC $CFLAGS -c "$ROOT/$src" -o "$obj"
done

$LD -m elf_i386 -T "$ROOT/os/user/linker.ld" -o "$OUT/mwtest.elf" \
    "$OUT/user-obj/os_user_v7_crt0.S.o" "$OUT/user-obj/os_user_v7_syscalls.S.o" \
    "$OBJ"/*.o \
    --start-group "$MWDIR/src/lib/libmwin.a" "$MWDIR/src/lib/libnano-X.a" \
    "$MWDIR/src/lib/libmwimages.a" --end-group
"$ELF2AOUT" --magic 0407 "$OUT/mwtest.elf" "$OUT/mwtest"
ls -la "$OUT/mwtest"
