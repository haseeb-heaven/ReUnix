# UDE Desktop Architecture

ReUnix's primary desktop for the V7 / IA-32 track is **UDE (Unix Desktop
Environment)**, a native C11 desktop written for this project. It runs directly
on the V7 framebuffer and input character devices and does not require X11,
MATE, GTK, D-Bus, or Microwindows. See ADR-001 and ADR-002 in
`docs/ARCHITECTURE_DECISIONS.md`.

## Layers

| Layer | Sources | Responsibility |
|---|---|---|
| Core primitives | `gui/ude/{font,fb,style,compositor,input,theme,wm}.c` | Pixel buffer, drawing primitives, compositor/clip regions, input event queue, theming, window manager model. |
| Desktop shell | `gui/ude/desktop.c`, `gui/ude/desktop.c` helpers (`panel`, launcher, lock screen, notifications, search, session, settings, shortcuts) | Panel/dock, launcher, desktop icons, window decorations, lock screen, quick settings, overview, taskbar, desktop widgets. |
| Applications | `gui/ude/{UApps,UGames,UEditor,UFiles,UTerminal,terminal,fileman,vi_mode,utrash,widgets,ude_nuklear,catalog}.c` | Built-in UDE apps: app manager, calculator, calendar, system monitor, UEditor, UFiles/file manager, terminal, games, settings, Nuklear overlay, trash/restore. |
| Platform abstraction | `gui/ude/{platform_host,platform_v7}.c`, `gui/ude/include/ude/ude_platform.h` | Host-side POSIX implementation used by tests and V7 syscall/device implementation used in the guest. |
| System monitor | `system-monitor/core/`, `system-monitor/backends/`, `system-monitor/ui/` | Kernel-backed telemetry backend and UMonitor UI window. |
| V7 entry point | `os/user/ude_main.c` | Opens `/dev/fb0`, `/dev/mouse`, `/dev/kbd`, drives the desktop loop and presents framebuffer blits. |

Nuklear (`vendor/third_party/nuklear/nuklear.h`) is an optional immediate-mode
widget layer enabled in host builds via `UDE_NUKLEAR_AVAILABLE`. It renders
through UDE's own drawing commands; it is not a windowing system dependency.

## Framebuffer and input path

1. `ude_main.c` opens `/dev/fb0` and issues `REUNIX_FB_IOCTL_GET_INFO` to learn
   the geometry, then allocates the UDE framebuffer.
2. Mouse events are read from `/dev/mouse`; keyboard events come from
   `/dev/kbd`. Both are translated into `ude_event` values and delivered to
   `ude_desktop_handle_event()`.
3. Changes mark dirty rectangles (`ude_desktop_render`). `ude_main.c` blits the
   dirty region (or full framebuffer) with `REUNIX_FB_IOCTL_BLIT_RECT`; the
   pointer cursor is drawn in a small patch and restored when it moves.
4. Idle periods wait on `REUNIX_FB_IOCTL_WAIT_TICK`; animation frames request
   ticks as well.

The framebuffer/input character devices are implemented in
`os/kernel/reunix/dev_fb.c` and `os/kernel/reunix/dev_input.c`; the UDE side
only uses their ioctl/read interfaces declared in `include/reunix/v7_devices.h`.

## Window lifecycle

`wm.c` owns the `ude_window_manager` and `ude_window` records. Each window has
a kind, title, geometry, state (`normal`, `minimized`, `maximized`), and
optional `draw`, `handle_event`, and `close` callbacks supplied by its
application. A window is created with `ude_wm_create_window()`, focused or
restored by the shell or taskbar, sent input through the manager's dispatch
order (topmost/focused first), and removed or hidden through minimize/close.
The compositor clips each window's drawing to its content area and the desktop
damage rectangles so redraws stay local.

## Launching

- `tools/build-ude.sh` cross-compiles the IA-32 guest desktop into
  `build-x86/ude` (a.out magic `0407`), using `os/user/v7_crt0.S`,
  `os/user/v7_syscalls.S`, `os/user/v7_libc.c`, `os/user/ude_main.c`, the
  `gui/ude` sources, `system-monitor`, and the V10 termlib/curses libraries.
- `tools/build-reunix-image.sh` calls it, installs `/bin/ude` on the `/usr`
  partition, and adds `/usr/bin/ude </dev/console >/dev/console 2>&1` to
  `/etc/rc` and `/.profile` so a single-user boot starts the desktop.

## Restoration provenance

- Native UDE sources, headers, and `tests/ude/` were restored from
  `feat/modern-ude` at `573523bf3853c43d41bd1fbb241e94508e501e6e`, the newest
  intact native UDE feature line. The Microwindows adapter (`mw_ude.c`,
  `mw_ude.h`, `v7compat.c`, `v7compat/`) and `test_microwindows.c` were left out
  per ADR-002.
- `gui/ude/utrash.c`, `gui/ude/include/ude/utrash.h`, `tests/ude/test_utrash.c`,
  and the matching `UApps.c` / `fileman.c` trash integration come from
  `feat/v10-userland` at `c01205794b47f52e306f646f3efb1d9f930fe39a` (added by
  `1d9c9a6`).
- `os/user/ude_main.c` comes from `feat/modern-ude` at `573523b`.
- `system-monitor/ui/` comes from `feat/modern-ude` at `573523b`, merged with
  the baseline's newer process accounting and PID-selection fields.
- `tools/build-ude.sh` was recreated for the baseline's userland and termlib
  layout from the same reference script.

## Testing

Host-side UDE tests live in `tests/ude/` and run under CTest:

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The `ude-tests` binary accepts a suite name (or `all`) and is registered as
individual CTest cases (`reunix-version`, `ude-desktop`, `ude-window-manager`,
`ude-input-queue`, `ude-compositor`, `ude-framebuffer`, `ude-terminal`,
`ude-platform-file-manager`, `ude-plasma-desktop`, `ude-shell-features`,
`ude-system-experience`, `ude-customization`, `ude-multitasking`,
`ude-mem-discovery`, `ude-rtc`, `ude-utrash`, `ude-windows`,
`ude-end-to-end`). Tests exercise the real C11 desktop modules through the
host platform adapter.

Guest/QEMU desktop verification requires a built disk image; it is recorded as
**BLOCKED** in this environment when the untracked V7/x86 baseline image
(`reunix-materials/extracted/v7x86-vm/v7x86-0.8a-vm/hd0.img`) is absent.

## Explicitly out of scope

- X11, MATE, GTK, GLib, cairo, D-Bus, and the custom True Unix sysroot shims in
  `os/user/` are reference-only per ADR-002. They are not part of the UDE build
  and must not become kernel or base-image dependencies.
- Microwindows/Nano-X (`gui/mw/`, the removed `mw_ude.c` adapter, and the
  V7 compatibility headers used only by that prototype) is archived reference
  code and is not restored into the default build.
- Non-IA-32 targets and architecture abstraction layers.
