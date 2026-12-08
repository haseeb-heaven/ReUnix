# Microwindows integration status

- Upstream: https://github.com/ghaerr/microwindows
- Pinned revision: `77c9a3559098ab9516b1dd84b3307147e94e0486`
- Local source: `reunix-materials/third_party/microwindows` (materials kit, ignored by git)
- Licence: MPL 1.1 (upstream LICENSE), with GPL 2.0 as the stated alternative
- Language: C

## Architecture (resolved from source)

`mwin` is a Win32-style widget library on the Nano-X API. The supported
standalone mode is `LINK_APP_INTO_SERVER=Y`, which compiles the Nano-X client
and server into one process (`NONETWORK=1`, no sockets) with `NANOWM=N` so no
competing window manager is linked. UDE remains the desktop: it owns the
window manager, compositor, session, input routing and framebuffer.

## Upstream modifications (minimal, documented)

1. `src/drivers/scr_ude.c` (new): UDE screen driver implementing
   `SCREENDEVICE`/`SUBDRIVER`. It renders into a UDE-owned 32-bit shadow
   surface and hands the aggregated update rectangle to UDE; RGB888 and
   RGB565 targets are supported with bounds clipping.
2. `src/drivers/Objects.rules`: selects `scr_ude.o` for `SCREEN=UDE`.
3. `src/Configs/config.ude-host`: host configuration using `SCREEN=UDE`,
   `MOUSE=NOMOUSE`, `KEYBOARD=NOKBD`, `LINK_APP_INTO_SERVER=Y`, `NANOWM=N`,
   `WINEXTRA=Y`, no PNG/FreeType/X11/SDL, no shared libraries.

## ReUnix-side adapter

- `gui/ude/include/ude/mw_ude.h`, `gui/ude/mw_ude.c`: UDE-owned widget API
  over mwin (window create/destroy, button, edit, list, scrollbar, dropdown),
  input translation (`MwDeliverMouseEvent`/`MwDeliverKeyboardEvent`), damage
  aggregation and client-to-screen helpers.
- `tests/ude/test_microwindows.c`: host prototype proving window creation,
  button command dispatch, edit focus and typing, list insertion, dropdown
  selection, damage tracking, screenshot output and clean destruction.

## Host results

- Microwindows builds with `make CONFIG=.../config.ude-host` (libmwin.a,
  libnano-X.a, libmwimages.a).
- `ctest -R microwindows` passes; all 17 UDE suites pass.
- `Build` integration lives in `tests/ude/CMakeLists.txt` and is skipped when
  the materials kit is absent.

## IA-32 results

- `ARCH=REUNIX` added to the Microwindows Arch.rules plus `config.ude-v7`;
  `libmwin.a`, `libnano-X.a` and `libmwimages.a` now build for
  `i386-unknown-none-elf` with the freestanding V7 toolchain.
- `tools/build-mw-v7-demo.sh` links `build-x86/mwtest` (a.out 0407) from the
  prototype test, the V7 runtime, the V7 compatibility layer and the three
  Microwindows libraries.
- Booted in QEMU (32 MB, IA-32): the guest runs `/usr/bin/mwtest` and writes
  `PASS microwindows` / `MWTEST EXIT 0`, and the rendered 800x600 PPM was
  extracted from the disk image.
- V7 compatibility layer (`gui/ude/v7compat`, `gui/ude/v7compat.c`) supplies
  the POSIX-shaped headers and libc pieces Microwindows needs; `usleep` and
  `signal` are explicitly ENOSYS, not silent successes.

## Known limitation

The V7 kernel caps a process at `MAXMEM` (`os/kernel/h/param.h`), so a
1280x720 32-bit Microwindows shadow (3.6 MB) plus a full UDE framebuffer does
not fit. The prototype therefore uses a 640x480 Microwindows screen and an
800x600 UDE framebuffer. Full-screen widget integration needs a memory-limit
decision or a tiled/shared surface design.

## Not yet done

Connecting the widget API to the real UDE applications (panel, launcher, file
manager, terminal, settings) inside the desktop session. The standalone
prototype is proven on both host and IA-32; the application integration is not.
