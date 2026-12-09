#!/bin/sh
# ReUnix project code; not part of original Research Unix V7.
# Build the IA-32 Microwindows desktop session -> build-x86/mwsession.
#
# The session is an upstream mwin demo application linked against a
# standalone Nano-X server (LINK_APP_INTO_SERVER=Y) with the Microwindows
# window manager built in (NANOWM=Y).  gui/mw/mw_v7host.c connects the
# Microwindows screen to /dev/fb0 and the input devices.

set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)
MWDIR="$ROOT/reunix-materials/third_party/microwindows"
CONFIG="$ROOT/gui/mw/config/config.reunix-v7"
OUT="$ROOT/build-x86"
OBJ="$OUT/mw-session-obj"
CC="${CC:-clang}"
LD="${LD:-ld.lld}"
ELF2AOUT="$ROOT/build/elf2aout"

if [ ! -d "$MWDIR/src/include" ]; then
    echo "Missing pinned Microwindows source at $MWDIR" >&2
    exit 1
fi
if [ ! -x "$ELF2AOUT" ]; then
    echo "Missing $ELF2AOUT (build host tools first: cmake --build build)" >&2
    exit 1
fi

# Stage the tracked ReUnix screen driver into the materials tree and make
# sure the Microwindows rules select it for SCREEN=V7FB.
cp "$ROOT/gui/mw/scr_v7fb.c" "$MWDIR/src/drivers/scr_v7fb.c"
if ! grep -q 'SCREEN), V7FB' "$MWDIR/src/drivers/Objects.rules"; then
    cat >> "$MWDIR/src/drivers/Objects.rules" << 'EOF'

# ReUnix V7 framebuffer screen driver
ifeq ($(SCREEN), V7FB)
MW_CORE_OBJS += $(MW_DIR_OBJ)/drivers/scr_v7fb.o
endif
EOF
fi
if ! grep -q 'ARCH), REUNIX' "$MWDIR/src/Arch.rules"; then
    cat >> "$MWDIR/src/Arch.rules" << 'EOF'

# ReUnix IA-32 freestanding target
ifeq ($(ARCH), REUNIX)
COMPILER = clang -target i386-unknown-none-elf -march=i386 -m32
DEFINES += -DUNIX=1 -DREUNIX=1
CFLAGS += -std=c11 -Os -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie -nostdinc
endif
EOF
fi

MW_CFLAGS="-I$ROOT/os/user/include -I$ROOT/gui/mw/v7compat -I$ROOT/gui/mw/include \
-I$ROOT/include -DHAVE_MMAP=0 -DHAVE_SELECT=0 -DHAVE_SIGNAL=0 \
-include $ROOT/gui/mw/v7compat/v7compat_prelude.h"

# Rebuild the Microwindows libraries for the V7 target.  The object tree is
# shared between configurations and Microwindows' own clean keeps stale host
# objects, so remove the build products outright.
if [ "${MW_SKIP_LIBS:-0}" != 1 ]; then
    rm -rf "$MWDIR/src/obj" "$MWDIR/src/lib" "$MWDIR/src/bin"
    make -C "$MWDIR/src" CONFIG="$CONFIG" EXTRAFLAGS="$MW_CFLAGS" -j4
fi

CFLAGS="-target i386-unknown-none-elf -march=i386 -m32 -std=c11 -Os -ffreestanding \
-ffunction-sections -fdata-sections \
-fno-builtin -fno-stack-protector -fno-pic -fno-pie -nostdinc \
-I$ROOT/os/user/include -I$ROOT/gui/mw/v7compat -I$ROOT/gui/mw/include \
-I$ROOT/include -I$ROOT/system-monitor/include -I$MWDIR/src/include \
-DUNIX=1 -DREUNIX=1 -DREUNIX_V7_TARGET=1 -DMWPIXEL_FORMAT=MWPF_TRUECOLORARGB \
-DSCREEN_WIDTH=1280 -DSCREEN_HEIGHT=720 -DLINK_APP_INTO_SERVER=1 \
-DNONETWORK=1 -DNANOWM=1 -DTHREADSAFE=0 \
-include $ROOT/gui/mw/v7compat/v7compat_prelude.h"

rm -rf "$OBJ"
mkdir -p "$OBJ"

AS_SRCS="
os/user/v7_crt0.S
os/user/v7_syscalls.S
"

C_SRCS="
os/user/v7_libc.c
gui/mw/v7compat.c
gui/mw/mw_inpututil.c
gui/mw/mw_v7host.c
gui/mw/mw_shellutil.c
gui/mw/mw_tar.c
gui/mw/mw_calutil.c
gui/mw/mw_calcutil.c
gui/mw/mw_editbuf.c
gui/mw/mw_theme.c
gui/mw/mw_config.c
gui/mw/mw_auth.c
gui/mw/mw_wm.c
gui/mw/mw_catalog.c
gui/mw/mw_fs.c
gui/mw/mw_ui.c
gui/mw/mw_desktop.c
gui/mw/mw_terminal.c
gui/mw/mw_files.c
gui/mw/mw_editor.c
gui/mw/mw_archive.c
gui/mw/mw_calendar.c
gui/mw/mw_calc.c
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
gui/mw/mw_sysmon.c
gui/mw/mw_settings.c
gui/mw/mw_clock.c
gui/mw/mw_viewer.c
gui/mw/mw_paint.c
gui/mw/mw_screenshot.c
gui/mw/mw_sysinfo.c
gui/mw/mw_diskusage.c
gui/mw/mw_docview.c
gui/mw/mw_about.c
gui/mw/mw_session.c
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

${LD} -m elf_i386 --gc-sections -T "$ROOT/os/user/linker.ld" -o "$OUT/mwsession.elf" \
    "$OBJ"/*.o \
    --start-group "$MWDIR/src/lib/libnano-X.a" --end-group
"$ELF2AOUT" --magic 0407 "$OUT/mwsession.elf" "$OUT/mwsession"
ls -la "$OUT/mwsession"
