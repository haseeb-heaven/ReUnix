#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Build the IA-32 V7/x86 UDE userland binary -> build-x86/ude (a.out magic 0407).

set -eu

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
OUT_DIR="${ROOT_DIR}/build-x86"
OBJ_DIR="${OUT_DIR}/user-obj"

CC="${CC:-clang}"
LD="${LD:-/opt/homebrew/opt/llvm/bin/ld.lld}"
if [ ! -x "${LD}" ]; then
    LD="ld.lld"
fi

ELF2AOUT="${ROOT_DIR}/build/elf2aout"
if [ ! -x "${ELF2AOUT}" ]; then
    echo "Missing ${ELF2AOUT}. Build host tools first (cmake --build build)." >&2
    exit 1
fi

mkdir -p "${OBJ_DIR}"

CFLAGS="-target i386-unknown-none-elf -march=i386 -m32 -std=c11 -Os -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie -nostdinc -Wall -Wextra -DREUNIX_V7_TARGET -I${ROOT_DIR}/os/user/include -I${ROOT_DIR}/gui/ude/include -I${ROOT_DIR}/system-monitor/include -I${ROOT_DIR}/include -I${ROOT_DIR}/userland/v10/include -I${ROOT_DIR}/vendor/third_party/nuklear -DUDE_NUKLEAR_AVAILABLE -Wno-gnu-offsetof-extensions -Wno-incompatible-pointer-types-discards-qualifiers -Wno-unused-function -Wno-unused-but-set-variable"

AS_SRCS="
os/user/v7_crt0.S
os/user/v7_syscalls.S
"

C_SRCS="
os/user/v7_libc.c
userland/v10/libtermlib/termlib.c
userland/v10/libcurses/curses.c
os/user/ude_main.c
gui/ude/UApps.c
gui/ude/UGames.c
gui/ude/catalog.c
gui/ude/compositor.c
gui/ude/desktop.c
gui/ude/devices.c
gui/ude/font.c
gui/ude/UEditor.c
gui/ude/fb.c
gui/ude/fileman.c
gui/ude/UFiles.c
gui/ude/settings.c
gui/ude/vi_mode.c
gui/ude/icons.c
gui/ude/input.c
gui/ude/monitor.c
gui/ude/notification.c
gui/ude/platform_v7.c
gui/ude/search.c
gui/ude/session.c
gui/ude/shortcut.c
gui/ude/terminal.c
gui/ude/UTerminal.c
gui/ude/theme.c
gui/ude/utrash.c
gui/ude/ude_nuklear.c
gui/ude/widgets.c
gui/ude/wm.c
system-monitor/core/monitor.c
system-monitor/core/sampler.c
system-monitor/core/process.c
system-monitor/core/cpu.c
system-monitor/core/memory.c
system-monitor/core/storage.c
system-monitor/core/network.c
system-monitor/core/system_info.c
system-monitor/backends/unix_kernel.c
system-monitor/backends/process_backend.c
system-monitor/backends/memory_backend.c
system-monitor/backends/storage_backend.c
system-monitor/backends/network_backend.c
system-monitor/ui/dashboard.c
system-monitor/ui/process_view.c
system-monitor/ui/cpu_view.c
system-monitor/ui/memory_view.c
system-monitor/ui/storage_view.c
system-monitor/ui/network_view.c
system-monitor/ui/graphs.c
"

OBJS=""
for src in ${AS_SRCS}; do
    obj="${OBJ_DIR}/$(echo "${src}" | tr '/' '_').o"
    ${CC} -target i386-unknown-none-elf -m32 -c "${ROOT_DIR}/${src}" -o "${obj}"
    OBJS="${OBJS} ${obj}"
done

for src in ${C_SRCS}; do
    obj="${OBJ_DIR}/$(echo "${src}" | tr '/' '_').o"
    ${CC} ${CFLAGS} -c "${ROOT_DIR}/${src}" -o "${obj}"
    OBJS="${OBJS} ${obj}"
done

${LD} -m elf_i386 -T "${ROOT_DIR}/os/user/linker.ld" -o "${OUT_DIR}/ude.elf" ${OBJS}
"${ELF2AOUT}" --magic 0407 "${OUT_DIR}/ude.elf" "${OUT_DIR}/ude"
ls -la "${OUT_DIR}/ude"

RUNTIME_OBJS="${OBJ_DIR}/os_user_v7_crt0.S.o ${OBJ_DIR}/os_user_v7_syscalls.S.o ${OBJ_DIR}/os_user_v7_libc.c.o ${OBJ_DIR}/userland_v10_libtermlib_termlib.c.o"
for cmd in clear uname; do
    cmd_obj="${OBJ_DIR}/os_user_cmd_${cmd}.c.o"
    ${CC} ${CFLAGS} -c "${ROOT_DIR}/os/user/cmd_${cmd}.c" -o "${cmd_obj}"
    ${LD} -m elf_i386 -T "${ROOT_DIR}/os/user/linker.ld" -o "${OUT_DIR}/${cmd}.elf" ${RUNTIME_OBJS} "${cmd_obj}"
    "${ELF2AOUT}" --magic 0407 "${OUT_DIR}/${cmd}.elf" "${OUT_DIR}/${cmd}"
    ls -la "${OUT_DIR}/${cmd}"
done

for cmd in cut paste head tail fold expand unexpand fmt xargs dirname printenv strings seq printf id groups vmstat renice tput ps mk useradd userdel hoc cpio; do
    cmd_obj="${OBJ_DIR}/user_commands_${cmd}.c.o"
    ${CC} ${CFLAGS} -c "${ROOT_DIR}/user/commands/${cmd}.c" -o "${cmd_obj}"
    ${LD} -m elf_i386 -T "${ROOT_DIR}/os/user/linker.ld" -o "${OUT_DIR}/${cmd}.elf" ${RUNTIME_OBJS} "${cmd_obj}"
    "${ELF2AOUT}" --magic 0407 "${OUT_DIR}/${cmd}.elf" "${OUT_DIR}/${cmd}"
    ls -la "${OUT_DIR}/${cmd}"
done

cmd_obj="${OBJ_DIR}/user_commands_compress.c.o"
${CC} ${CFLAGS} -c "${ROOT_DIR}/user/commands/compress/compress.c" -o "${cmd_obj}"
${LD} -m elf_i386 -T "${ROOT_DIR}/os/user/linker.ld" -o "${OUT_DIR}/compress.elf" ${RUNTIME_OBJS} "${cmd_obj}"
"${ELF2AOUT}" --magic 0407 "${OUT_DIR}/compress.elf" "${OUT_DIR}/compress"
ls -la "${OUT_DIR}/compress"
