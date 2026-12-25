#!/usr/bin/env bash
# Boot the UnixWare 1.0 (SVR4.2-derived) build-host image with Tenox's LEMU QEMU fork.
set -euo pipefail
WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"
UXDIR="${REUNIX_UNIXWARE_DIR:-$WORKDIR/unixware10/unixware10x86-lemu}"
MON_PORT="${UNIXWARE_MON_PORT:-4445}"
TELNET_PORT="${UNIXWARE_TELNET_PORT:-25023}"
TFTP_DIR="${UNIXWARE_TFTP_DIR:-}"
EXTRA_DISK="${UNIXWARE_EXTRA_DISK:-}"
RAM_MB="${UNIXWARE_RAM:-32}"
if [ ! -f "$UXDIR/unixware10.qcow2" ]; then
    echo "missing UnixWare 1.0 image directory: $UXDIR" >&2
    echo "Unpack unixware10x86-lemu.tar.lz into $UXDIR first (see docs/SYSV_KDE_TRACK.md)." >&2
    exit 1
fi
if [ -n "${LEMU_QEMU:-}" ]; then
    QEMU="$LEMU_QEMU"
else
    case "$(uname -s)-$(uname -m)" in
        Darwin-arm64) QEMU="$UXDIR/bin/macos-arm64/qemu-system-i386" ;;
        Linux-x86_64) QEMU="$UXDIR/bin/linux-x86_64/qemu-system-i386" ;;
        Linux-aarch64) QEMU="$UXDIR/bin/linux-aarch64/qemu-system-i386" ;;
        *) echo "no LEMU QEMU binary for $(uname -sm); set LEMU_QEMU" >&2; exit 1 ;;
    esac
fi
NETDEV="user,id=n0,net=192.168.1.0/24,host=192.168.1.10,dns=192.168.1.1,hostfwd=tcp:127.0.0.1:$TELNET_PORT-192.168.1.112:23"
if [ -n "$TFTP_DIR" ]; then
    NETDEV="$NETDEV,tftp=$TFTP_DIR"
fi
EXTRA_DISK_ARGS=()
if [ -n "$EXTRA_DISK" ]; then
    EXTRA_DISK_ARGS=(-drive "file=$EXTRA_DISK,if=none,id=hd1,format=qcow2" -device ide-hd,drive=hd1,bus=ide.1,unit=0)
fi
exec "$QEMU" \
    -name "UnixWare 1.0 Pentium PC" \
    -M pc-i440fx-11.2 -cpu pentium -m "$RAM_MB" \
    -rtc base=localtime \
    -vga std \
    -display none \
    -drive "file=$UXDIR/unixware10.qcow2,if=none,id=hd0,format=qcow2" \
    -device ide-hd,drive=hd0,bus=ide.0,unit=0,cyls=987,heads=16,secs=63,bios-chs-trans=none,cmd-during-drq=on \
    "${EXTRA_DISK_ARGS[@]}" \
    -drive if=floppy,index=0,id=fd0 -global isa-fdc.fallback=144 \
    -boot order=c,menu=off \
    -serial null \
    -netdev "$NETDEV" \
    -device wd8003,netdev=n0,iobase=0x300,irq=3 \
    -monitor "telnet:127.0.0.1:$MON_PORT,server,nowait" \
    "$@"
