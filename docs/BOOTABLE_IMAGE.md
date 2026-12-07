# Bootable V7/x86 demo

Before adding ReUnix kernel or desktop code, use the original V7/x86 image as the smallest end-to-end feasibility demo. It proves that the 32-bit x86 source foundation can be launched in an emulator and gives us a known-good Unix userland baseline.

## Files

The local ignored materials kit contains:

```text
reunix-materials/boot-images/reunix-v7x86-0.8a.iso
reunix-materials/boot-images/v7x86-0.8a-boot.img
reunix-materials/extracted/v7x86-vm/v7x86-0.8a-vm/hd0.img
```

The ISO can be attached to QEMU, VirtualBox, VMware, or written to optical media. The reference disk can be used with the supplied legacy VM configuration. USB boot requires writing an image to a physical device and is intentionally not automated here.

## QEMU launch probe

Run from the repository root:

```sh
qemu-system-i386 \
  -M pc \
  -m 16M \
  -cdrom reunix-materials/boot-images/reunix-v7x86-0.8a.iso \
  -boot d
```

For a bounded headless launch probe:

```sh
timeout 12 qemu-system-i386 \
  -M pc \
  -m 16M \
  -cdrom reunix-materials/boot-images/reunix-v7x86-0.8a.iso \
  -boot d \
  -display none \
  -serial stdio \
  -monitor none
```

The legacy image is VGA-oriented and may not emit useful serial text. A timeout exit after QEMU starts is only a launch probe; full validation requires an interactive display session. The original instructions state that the V7/x86 boot prompt accepts Enter, then the shell accepts Ctrl-D, and the `guest` account has no password.

## Scope guard

This demo is strictly 32-bit x86. It is a feasibility and baseline test, not the ReUnix desktop. Do not add another architecture until the x86 baseline, kernel boundary, image build, and desktop vertical slice are working.

