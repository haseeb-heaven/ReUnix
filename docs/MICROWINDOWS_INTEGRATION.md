# Microwindows integration

- Upstream: https://github.com/ghaerr/microwindows
- Pinned revision: `77c9a3559098ab9516b1dd84b3307147e94e0486`
- Local source: `reunix-materials/third_party/microwindows` (materials kit, ignored by git)
- Licence: MPL 1.1 (upstream LICENSE), with GPL 2.0 as the stated alternative
- Language: C

## Architecture

The ReUnix desktop is a Microwindows Nano-X session, not a custom GUI:

- `LINK_APP_INTO_SERVER=Y` compiles the Nano-X client and server into the
  session process (`NONETWORK=1`, no sockets).
- `NANOWM=Y` builds the Microwindows window manager into the server, so
  windows get decorations and management without a separate process.
- `MICROWIN=N` and `WINEXTRA=N`: the mwin Win32-style API and the Win32
  compatibility extensions are not built. The session uses the Nano-X
  (`Gr*`) API only.
- `SCREEN=V7FB`, `MOUSE=NOMOUSE`, `KEYBOARD=NOKBD`: ReUnix supplies the
  screen and input devices.

### ReUnix-side components (`gui/mw/`)

- `scr_v7fb.c` (new screen driver): Microwindows renders into its own
  surface; damaged rectangles are handed to the host through an update
  callback. Staged into the materials tree by the build script, where
  `drivers/Objects.rules` selects it for `SCREEN=V7FB`.
- `mw_v7host.c`: opens `/dev/fb0`, presents damaged rectangles with
  `REUNIX_FB_IOCTL_BLIT_RECT`, and injects `/dev/mouse` and `/dev/kbd`
  events into the in-process server (`GsHandleMouseStatus`,
  `GsDeliverKeyboardEvent`).
- `mw_session.c`: creates the desktop, panel and a managed window with the
  Nano-X API and runs a timeout-based event loop.
- `config/config.reunix-v7`: the tracked Microwindows configuration.
- `v7compat/`, `v7compat.c`: the freestanding V7 libc shim needed by the
  Microwindows IA-32 build.

### Build

`tools/build-mw-session.sh` prepares the materials tree, builds the
Microwindows libraries for the V7 target and links `build-x86/mwsession`
(a.out magic 0407). CMake exposes it as the `microwindows-session` target;
`tools/build-reunix-image.sh` installs it as `/bin/mwsession` and starts it
from `/.profile` and `/etc/rc`.

## Runtime

The V7 framebuffer is 1280x720x32. The session surface is 640x480,
centered on the screen, because of the per-process memory limit; the
Microwindows surface (1.2 MB) is the dominant allocation. `MAXMEM` in
`os/kernel/h/param.h` remains the constraint for a larger surface.

## Verification

QEMU (`qemu-system-i386 -M pc -m 64M -vga std`) boots the ReUnix 0.0.3
image. After login, `/usr/bin/mwsession` runs: the desktop, panel, a
managed window and its decorations are visible in the framebuffer, and
keystrokes and mouse motion reach the Nano-X window. The framebuffer is
captured headlessly with the QEMU monitor `pmemsave`; the serial console
and a session log at `/tmp/mw.log` record the run.

## Not yet done

- Larger screen surfaces need a memory-limit decision.
- The desktop currently starts one managed demo window; a launcher,
  terminal, file manager and clock applications are the next increment.
- Materials-kit provenance: only ReUnix-side sources are tracked in git;
  the pinned Microwindows tree comes from the materials kit.
