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

## Release image naming

ReUnix release images follow `reunix-<version>-<architecture>.iso`, for example:

```text
reunix-0.0.2-x86.iso
```

The version is the numeric part of the root `VERSION` file, so the stage suffix is
not part of the artifact name. CMake derives the same name in `REUNIX_IMAGE_NAME`.
Upstream artifacts keep their original names verbatim; they are never renamed into
this scheme.

## Verified launch record

On 2026-12-08 the upstream `reunix-v7x86-0.8a.iso` was started headlessly under
QEMU with a serial log, a monitor socket, and VGA screendumps:

```sh
mkdir -p /tmp/rxqemu
qemu-system-i386 -M pc -m 16M \
  -cdrom reunix-materials/boot-images/reunix-v7x86-0.8a.iso \
  -boot d -vga std -display none \
  -serial file:/tmp/rxqemu/serial.log \
  -monitor unix:/tmp/rxqemu/monitor.sock,server,nowait \
  -pidfile /tmp/rxqemu/qemu.pid -daemonize
```

Interactive steps were driven over the monitor socket with
`sendkey` and verified with `screendump`:

| Step | Screenshot | Observed |
| --- | --- | --- |
| 15 s after boot | `shot-15s.ppm` | U7/x86 "Info" panel with the "Install? Yes / No" menu |
| 30 s after boot | `shot-30s.ppm` | Same installer screen, unchanged |
| `down`, `ret` | `shot-shell.ppm` | "You have chosen to exit", "Exit to shell? Yes / No" |
| `ret` | `shot-prompt.ppm` | Live Bourne shell prompt `#` |
| `echo hello-from-v7` | `shot-echo.ppm` | Shell echoed the command and printed `hello-from-v7` |

`serial.log` stayed empty (0 bytes) for the whole session because the image
drives VGA text output only, so `screendump` is the authoritative evidence
channel here.

What this proves: the historical V7/x86 baseline boots, the V7 Bourne shell
runs, and V7 commands execute inside the emulator.

What this does not prove: the image contains no UDE code and no ReUnix code, so
it demonstrates neither the desktop nor a graphical session. A ReUnix image named
`reunix-0.0.2-x86.iso` that boots into UDE does not exist yet.

## Scope guard

This demo is strictly 32-bit x86. It is a feasibility and baseline test, not the ReUnix desktop. Do not add another architecture until the x86 baseline, kernel boundary, image build, and desktop vertical slice are working.

## ReUnix V7/x86 + UDE bootable disk image

Build the host tools, C11-modernized V7/x86 kernel (`build-x86/unix`), IA-32 UDE binary (`build-x86/ude`), and complete bootable disk image (`build-x86/reunix-0.0.2-x86.img`):

```sh
cmake -S . -B build
cmake --build build --parallel
make x86-image
```

Boot the image in QEMU (fullscreen scaled to your display, or omit `-full-screen` for a 1280x720 window):

```sh
make run-x86
# Or directly:
qemu-system-i386 \
  -M pc \
  -m 32M \
  -drive file=build-x86/reunix-0.0.2-x86.img,format=raw,media=disk \
  -vga std \
  -display cocoa,zoom-to-fit=on \
  -full-screen \
  -serial stdio
```

1. At `BOOT [hd(0,0)unix]:`, press `Enter` to load `/unix`.
2. `/.profile` automatically mounts `/usr` and launches `/usr/bin/ude` at `1280x720x32` over `/dev/fb0`, `/dev/mouse`, and `/dev/kbd`.
3. Inside UDE, use the top panel, bottom dock, desktop icons, File Manager, and Terminal (`dmr@ReUnix:~$ `) running real Research Unix V7 `/bin/sh` commands (`ls /`, `cat /etc/motd`).
4. Press `Ctrl+Q` (or File -> Exit) to exit UDE and drop to the `#` V7 console.


