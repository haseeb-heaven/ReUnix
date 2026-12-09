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

The V7 framebuffer is 1280x720x32, and the Microwindows session renders at the full
1280x720x32 resolution. `MAXMEM` in `os/kernel/h/param.h` is set to `(64*48)` (12 MiB,
`ctod = 24576 < nswap = 32000`) so the ~3.52 MiB surface and all in-process GUI
applications fit comfortably within V7's process limit.

## UDE Desktop Shell & Hybrid Application Architecture

ReUnix provides ONE unified, MATE-inspired desktop environment (`gui/mw/`) over
Microwindows/Nano-X combining `14` native C11 GUI applications and `42`
installed V7/V10 Unix CLI utilities in a single coherent catalog (`mw_catalog.c`)
with six categories (`All Apps`, `Accessories`, `Graphics`, `Office`, `System`,
`Utilities`). All GUI applications use pure-C11 userland/kernel interfaces in
process and keep `mwsession` within Research Unix V7 IA-32's 1023-page
(`4,190,208`-byte) single-PDE limit via `--gc-sections` and on-demand heap
buffers:

- `mw_desktop.c` + `mw_wm.c`: UDE shell with ReUnix logo launcher button +
  hover tooltip, unified MATE-style launcher (live search across GUI apps and
  `[CLI]` Unix tools, mouse wheel & `PgUp`/`PgDn` scrolling), single-click
  select / double-click launch, rubber-band multi-select + `Ctrl`+click toggle,
  12-item right-click desktop & window context menus, virtual desktops `[1..4]`,
  Window Overview `[OV]`, Show Desktop `[D]`, taskbar overflow scrolling (`<`/`>`),
  `Alt+Tab`/`Ctrl+Tab` cycling, 12 themes (`Breeze Dark`, `Breeze Light`,
  `Adwaita Dark`, `Adwaita Light`, `Nordic`, `Dracula`, `Catppuccin Mocha`,
  `Catppuccin Latte`, `Solarized Dark`, `Solarized Light`, `High Contrast`,
  `ReUnix Classic`), and 5 wallpapers + 4 scaling modes.
- `mw_terminal.c` (`UTerminal`): in-process V7/V10 shell with 48-line scrollback,
  history, and `mw_terminal_run_command()` integration for `[CLI]` launcher items.
- `mw_files.c` (`UFiles`): 2-pane file explorer with Places sidebar (`Home`, `/`,
  `/tmp`, `/etc`, `/usr`, `/bin`, `Trash`), Icon/List view toggle, hidden files
  toggle, Copy/Cut/Paste/Trash, and right-click file context menu.
- `mw_editor.c` (`UEditor` + `mw_editbuf.c`), `mw_archive.c` (`UArchive` + `mw_tar.c`),
  `mw_calendar.c` (`UCalendar` + `mw_calutil.c`), `mw_calc.c` (`UCalculator` +
  `mw_calcutil.c` scientific/memory/history), `mw_clock.c` (`UClock` + stopwatch/timer),
  `mw_viewer.c` (`UViewer` PPM/BMP viewer), `mw_paint.c` (`UPaint`),
  `mw_screenshot.c` (`UScreenshot`), `mw_sysinfo.c` (`USysInfo`), `mw_about.c` (`UAbout`).
- `mw_sysmon.c` (`UMonitor` + `system-monitor/`): 7-tab system monitor with
  real `/dev/fb0` kernel ioctl telemetry, 1s wall-clock `v7_time()` sampling,
  real kernel uptime (`fb_boot_epoch`), ring-buffer charts, process sorting/filtering,
  and permission-checked process termination.
- `mw_settings.c` (`USettings` + `mw_config.c`): 12-theme Appearance &
  Workspace/Input settings persisted per-user to `~/.ude.conf` (with `/etc/ude.conf`
  fallback).
- `mw_auth.c`: salted SHA-256 `/etc/shadow` verification and `/etc/passwd` lookup
  used by `mw_session.c` to drop root to `reunix` (`uid=1000`, `gid=1000`).

Verification: `23/23` CTest passing, `PASS qemu-mouse-cursor`, and `PASS kernel-security-guard`.

### Known Scope Boundaries

- `mw_ui.c` registers one `mw_app` instance per application ID (multiple
  independent windows of the same app are not yet supported).
- `scr_v7fb.c` targets a single `1280x720x32` Bochs VBE framebuffer (multi-monitor
  hardware detection/arrangement is not implemented).

### Mouse Cursor Fix (`MOUSE=NOMOUSE`)

Because `config.reunix-v7` uses `MOUSE=NOMOUSE` (`mou_null.c`, returning `-2`),
Microwindows' `GdOpenMouse()` initially hid the cursor (`curvisible = -1`).
`mw_v7host_show_cursor()` advances `curvisible` to `1` after `GrOpen()` and
`mw_v7host_present_cursor()` uses `mw_inpututil.c` to flush both the previous and
new cursor bounding rectangles cleanly.

## Verification

- Host CTest suite (`cmake --build build && ctest --test-dir build --output-on-failure`):
  13/13 tests pass, including `mw-shellutil`, `mw-tar`, `mw-calutil`, `mw-calcutil`,
  `mw-mouse`, `mw-editbuf`, `v10-userland-commands`, `v10-curses`, `reunix-accounts`,
  and `vendor-v7-sources`.
- Pixel-level QEMU mouse verification (`tests/mw/run-qemu-mouse-test.sh`) confirms
  the cursor is visibly drawn at `(640,360)` and moves cleanly to `(760,440)`.
- QEMU disk image (`build-x86/reunix-0.0.4-x86.img`) & bootable El Torito ISO
  (`build-x86/reunix-0.0.4-x86.iso`) verified in `qemu-system-i386 -M pc -m 128M -vga std`.
  Screenshots and serial logs are archived under `docs/evidence/ude-mw-*.png` and
  `docs/evidence/mw-qemu-e2e-log.txt`.
- Issue #54 kernel security regression suite (`tests/kernel/run-qemu-security-tests.sh`)
  passes against the `0.0.4` image (`PASS kernel-security-guard`).
