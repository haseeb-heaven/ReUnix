#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Reproducibly compiles and links the C11-modernized V7/x86 kernel into
# build-x86/unix (a.out) and build-x86/unix.elf (ELF32).
set -eu

LC_ALL=C
export LC_ALL

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OUT_DIR="${BUILD_X86_DIR:-$ROOT/build-x86}"
OBJDIR="$OUT_DIR/kernel-obj"
ELF2AOUT="${ELF2AOUT:-$ROOT/build/elf2aout}"
CLANG="${CLANG:-clang}"
LD_LLD="${LD_LLD:-}"

if [ -z "$LD_LLD" ]; then
    if command -v ld.lld >/dev/null 2>&1; then
        LD_LLD=$(command -v ld.lld)
    elif [ -x /opt/homebrew/opt/llvm/bin/ld.lld ]; then
        LD_LLD=/opt/homebrew/opt/llvm/bin/ld.lld
    else
        echo "error: ld.lld not found; install LLVM or set LD_LLD" >&2
        exit 1
    fi
fi

if ! command -v "$CLANG" >/dev/null 2>&1; then
    echo "error: clang not found; install LLVM or set CLANG" >&2
    exit 1
fi
if [ ! -x "$ELF2AOUT" ]; then
    echo "error: missing $ELF2AOUT (build host tools first: cmake -S . -B build && cmake --build build)" >&2
    exit 1
fi

rm -rf "$OBJDIR"
mkdir -p "$OBJDIR" "$OUT_DIR"

CFLAGS="-target i386-unknown-none-elf -std=c11 -Os -ffreestanding -fcommon \
  -mno-sse -mno-sse2 -mno-mmx -mno-3dnow \
  -fno-builtin -fno-stack-protector -fno-pic -fno-pie \
  -nostdlib -nostdinc -I$ROOT/include -I$ROOT/os/kernel/h"

"$CLANG" -target i386-unknown-none-elf -c "$ROOT/os/kernel/conf/mch.S" -o "$OBJDIR/mch.o"

OBJECTS="$OBJDIR/mch.o"

for src in "$ROOT/os/kernel/conf/c.c" \
           "$ROOT"/os/kernel/sys/*.c \
           "$ROOT"/os/kernel/dev/*.c \
           "$ROOT"/os/kernel/reunix/*.c; do
    [ -e "$src" ] || continue
    base=$(basename "$src" .c)
    obj="$OBJDIR/${base}.o"
    "$CLANG" $CFLAGS -c "$src" -o "$obj"
    OBJECTS="$OBJECTS $obj"
done

"$LD_LLD" -T "$ROOT/os/kernel/linker.ld" -nostdlib -o "$OUT_DIR/unix.elf" $OBJECTS
"$ELF2AOUT" --magic 0410 "$OUT_DIR/unix.elf" "$OUT_DIR/unix"

if command -v sha256sum >/dev/null 2>&1; then
    SHA=$(sha256sum "$OUT_DIR/unix" | awk '{print $1}')
else
    SHA=$(shasum -a 256 "$OUT_DIR/unix" | awk '{print $1}')
fi
ls -la "$OUT_DIR/unix"
echo "sha256 $OUT_DIR/unix $SHA"
