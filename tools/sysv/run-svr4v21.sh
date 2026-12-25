#!/usr/bin/env bash
# Boot the installed AT&T UNIX System V/386 Release 4.0 Version 2.1 disk under QEMU.
set -euo pipefail
WORKDIR="${REUNIX_SYSV_WORKDIR:-$HOME/.capy/work/sysv}"
DISK="${SVR4_DISK:-$WORKDIR/vm/svr4.qcow2}"
QEMU="${QEMU_SYSTEM_I386:-qemu-system-i386}"
MON_PORT="${SVR4_MON_PORT:-4444}"
if [ ! -f "$DISK" ]; then
    echo "missing SVR4 disk image: $DISK" >&2
    echo "Install the SVR4.0 v2.1 base floppies into a 496M qcow2 first (see docs/SYSV_KDE_TRACK.md)." >&2
    exit 1
fi
exec "$QEMU" -m 64 -display none -vga std -boot c \
    -drive "file=$DISK,if=ide,format=qcow2" \
    -nic none \
    -serial "file:$WORKDIR/vm/svr4.serial.log" \
    -monitor "telnet:127.0.0.1:$MON_PORT,server,nowait" \
    "$@"
