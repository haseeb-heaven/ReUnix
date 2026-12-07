#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
VERSION=$(tr -d '[:space:]' < "$ROOT/VERSION" | sed 's/-.*$//')
OUTDIR="$ROOT/build-x86"
ISO_NAME="reunix-${VERSION}-x86.iso"
IMG_NAME="reunix-${VERSION}-x86.img"

mkdir -p "$OUTDIR/iso/boot"

nasm -f elf32 "$ROOT/boot/x86/boot.S" -o "$OUTDIR/boot.o"
nasm -f elf32 "$ROOT/boot/x86/flat_entry.S" -o "$OUTDIR/flat_entry.o"
nasm -f bin "$ROOT/boot/x86/bootsect.S" -o "$OUTDIR/bootsect.bin"

clang -target i686-unknown-none-elf -ffreestanding -fno-builtin -fno-stack-protector \
  -nostdlib -nostdinc -Wall -Wextra -Wpedantic -Werror \
  -c "$ROOT/boot/x86/kernel.c" -o "$OUTDIR/kernel.o"

/opt/homebrew/bin/ld.lld -T "$ROOT/boot/x86/linker_flat.ld" -nostdlib \
  -o "$OUTDIR/reunix-flat.elf" "$OUTDIR/flat_entry.o" "$OUTDIR/kernel.o"
llvm-objcopy -O binary "$OUTDIR/reunix-flat.elf" "$OUTDIR/reunix-flat.bin"

python3 - <<PY
boot = open('$OUTDIR/bootsect.bin','rb').read()
kern = open('$OUTDIR/reunix-flat.bin','rb').read()
img = bytearray(1474560)
img[:len(boot)] = boot
img[512:512+len(kern)] = kern
open('$OUTDIR/$IMG_NAME','wb').write(img)
open('$OUTDIR/iso/boot/boot.img','wb').write(img)
print('img ok')
PY

cp "$OUTDIR/$IMG_NAME" "$OUTDIR/iso/boot/boot.img"
hdiutil makehybrid -o "$OUTDIR/$ISO_NAME" -eltorito-boot "$OUTDIR/iso/boot/boot.img" \
  -no-emul-boot -iso -joliet "$OUTDIR/iso" >/dev/null

echo "Built: $OUTDIR/$IMG_NAME"
echo "Built: $OUTDIR/$ISO_NAME"
