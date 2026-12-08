#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Compiles and links the C11-modernized V7/x86 kernel into build-x86/unix.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
OBJDIR="$ROOT/build-x86/kernel-obj"
ELF2AOUT="${ELF2AOUT:-$ROOT/build/elf2aout}"
LD_LLD="${LD_LLD:-/opt/homebrew/bin/ld.lld}"
CLANG="${CLANG:-clang}"

mkdir -p "$OBJDIR"

CFLAGS="-target i386-unknown-none-elf -std=c11 -Os -ffreestanding -fcommon \
  -mno-sse -mno-sse2 -mno-mmx -mno-3dnow \
  -fno-builtin -fno-stack-protector -fno-pic -fno-pie \
  -nostdlib -nostdinc -I$ROOT/include -I$ROOT/os/kernel/h"

$CLANG -target i386-unknown-none-elf -c "$ROOT/os/kernel/conf/mch.S" -o "$OBJDIR/mch.o"

OBJECTS="$OBJDIR/mch.o"

for src in "$ROOT/os/kernel/conf/c.c" \
           "$ROOT"/os/kernel/sys/*.c \
           "$ROOT"/os/kernel/dev/*.c \
           "$ROOT"/os/kernel/reunix/*.c; do
  [ -e "$src" ] || continue
  base=$(basename "$src" .c)
  obj="$OBJDIR/${base}.o"
  $CLANG $CFLAGS -c "$src" -o "$obj"
  OBJECTS="$OBJECTS $obj"
done

"$LD_LLD" -T "$ROOT/os/kernel/linker.ld" -nostdlib -o "$ROOT/build-x86/unix.elf" $OBJECTS
"$ELF2AOUT" --magic 0410 "$ROOT/build-x86/unix.elf" "$ROOT/build-x86/unix"
ls -la "$ROOT/build-x86/unix"
