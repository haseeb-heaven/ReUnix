#!/bin/sh
# ReUnix project code; not part of original AT&T / Bell Labs Unix.
# Build the IA-32 MATE-inspired hybrid desktop session -> build-x86/umatesession.

set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/build-x86"
OBJ="$OUT/mate-obj"
CC="${CC:-clang}"
LD="${LD:-ld.lld}"
ELF2AOUT="$ROOT/build/elf2aout"

if [ ! -x "$ELF2AOUT" ]; then
    echo "Missing $ELF2AOUT (build host tools first: cmake --build build)" >&2
    exit 1
fi

mkdir -p "$OBJ"

CFLAGS="-target i386-unknown-none-elf -march=i386 -m32 -std=c11 -Os -ffreestanding \
-ffunction-sections -fdata-sections \
-fno-builtin -fno-stack-protector -fno-pic -fno-pie -nostdinc \
-Wall -Wextra -DREUNIX_V7_TARGET \
-I$ROOT/os/user/include -I$ROOT/os/user/compat \
-I$ROOT/gui/mate/include -I$ROOT/include -I$ROOT/system-monitor/include"

AS_SRCS="
os/user/v7_crt0.S
os/user/v7_syscalls.S
"

C_SRCS="
os/user/v7_libc.c
gui/mate/umate_font.c
gui/mate/umate_theme.c
gui/mate/umate_gfx.c
gui/mate/umate_wm.c
gui/mate/umate_fs.c
gui/mate/umate_shell.c
gui/mate/umate_session.c
gui/mate/apps/umate_files.c
gui/mate/apps/umate_terminal.c
gui/mate/apps/umate_editor.c
gui/mate/apps/umate_sysmon.c
gui/mate/apps/umate_diskusage.c
gui/mate/apps/umate_archive.c
gui/mate/apps/umate_calc.c
gui/mate/apps/umate_calendar.c
gui/mate/apps/umate_viewer.c
gui/mate/apps/umate_paint.c
gui/mate/apps/umate_screenshot.c
gui/mate/apps/umate_settings.c
system-monitor/core/monitor.c
system-monitor/core/sampler.c
system-monitor/core/cpu.c
system-monitor/core/memory.c
system-monitor/core/process.c
system-monitor/core/storage.c
system-monitor/core/network.c
system-monitor/core/system_info.c
system-monitor/backends/unix_kernel.c
system-monitor/backends/process_backend.c
system-monitor/backends/memory_backend.c
system-monitor/backends/storage_backend.c
system-monitor/backends/network_backend.c
"

for src in ${AS_SRCS}; do
    obj="$OBJ/$(echo "${src}" | tr '/' '_').o"
    ${CC} -target i386-unknown-none-elf -m32 -c "${ROOT}/${src}" -o "${obj}"
done
for src in ${C_SRCS}; do
    obj="$OBJ/$(echo "${src}" | tr '/' '_').o"
    # shellcheck disable=SC2086
    ${CC} ${CFLAGS} -c "${ROOT}/${src}" -o "${obj}"
done

${LD} -m elf_i386 --gc-sections -T "$ROOT/os/user/linker.ld" -o "$OUT/umatesession.elf" "$OBJ"/*.o
"$ELF2AOUT" --magic 0407 "$OUT/umatesession.elf" "$OUT/umatesession"
ls -la "$OUT/umatesession"
