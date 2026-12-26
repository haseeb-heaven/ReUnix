# UDE Desktop Architecture

ReUnix's primary desktop for the V7 / IA-32 track is **UDE (Unix Desktop
Environment)**, a native C11 desktop written for this project. It runs directly
on the V7 framebuffer and input character devices and does not require X11,
MATE, GTK, D-Bus, or Microwindows. See ADR-001 and ADR-002 in
`docs/ARCHITECTURE_DECISIONS.md`.

Alongside UDE, the V7 / IA-32 image carries an independent **X11 graphics
foundation** (`/usr/bin/Xorg`, libX11, the `/usr/bin/xwatch` supervisor and
the QEMU W2 test): a C11 X11 wire-protocol server over `/dev/fb0`, `/dev/kbd`
and `/dev/mouse`, with a built-in ICCCM window manager, SHAPE/RANDR/RENDER
subsets, multi-mode framebuffer and crash-restart recovery. UDE does not
depend on it and its own KDE-style desktop path is unchanged; the X11 stack
exists so X11 clients can run on the V7 track. Details and guest evidence are
in `docs/X11_GRAPHICS_FOUNDATION.md`.

## KDE-style direction

Per ADR-005 ("KDE-styled UDE now"), the V7/IA-32 desktop is styled after KDE
Plasma using only native C11 code. It is labelled **KDE-style UDE** / **ReUnix
UDE** in the UI and docs; it is not KDE software and contains no Qt, KDE, C++
or X11 code. The System V track is not used.

- **Breeze theme**: `ude_theme_breeze_dark()` ("Breeze Dark") is the desktop
  default and `ude_theme_breeze_light()` ("Breeze") is the light palette, both
  with the KDE Breeze accent blue `#3daee9` (61, 174, 233), 4 px corner radius
  and Breeze spacing. `Midnight`/`Paper` remain the historical index-0/index-1
  themes for compatibility.
- **Breeze window decoration**: when `theme->corner_radius > 0`, the
  compositor rounds window corners (restoring the pixels behind them) and draws
  round Breeze-style minimize, maximize and red close buttons with glyphs.
- **Bottom panel** (KDE Plasma layout): Kickoff-style application launcher on
  the left, four pinned favourites (Terminal, Files, Editor, Settings),
  task-manager buttons for every open window (click to minimise/restore,
  right-click for Minimize/Maximize/Close), system tray (clipboard,
  notifications, Quick Settings), KRunner search pill, digital clock (click
  opens Calendar) and a Show Desktop strip.
- **Kickoff launcher**: categories sidebar (Favorites, Applications, System,
  Utilities, Graphics, Office, Games), search field, app list, and Leave
  buttons (Lock, Log Out, Shut Down), plus keyboard navigation (type to filter,
  Up/Down, Enter, Esc).
- **KRunner global search** (`Alt+Space` or `Ctrl+Alt+Space`, or the panel
  Search pill): ranks Application, Action and File results deterministically,
  supports Up/Down selection and Enter to launch.
- **App set reachable from the launcher**: Terminal (Konsole-style), Files
  (Dolphin-style file manager), Editor (Kate-style editor), System Settings,
  System Monitor (UMonitor), Calculator, Calendar, Paint, Trash, Games, Devices
  and the Unix utilities browser. No image viewer app was present in the
  restored UDE catalog.

## Layers

| Layer | Sources | Responsibility |
|---|---|---|
| Core primitives | `gui/ude/{font,fb,style,compositor,input,theme,wm}.c` | Pixel buffer, drawing primitives, compositor/clip regions, Breeze decorations and rounded corners, input event queue, theming, window manager model. |
| KDE-style models | `gui/ude/kde.c`, `gui/ude/include/ude/ude_kde.h` | Pure C11 Kickoff category/menu filtering, KRunner query ranking (apps/actions/files), Leave actions, and task-manager window list/activate/minimise/close logic. Host-testable without a framebuffer. |
| Desktop shell | `gui/ude/desktop.c` helpers (`panel`, Kickoff launcher, KRunner overlay, lock screen, notifications, session, settings, shortcuts) | Bottom panel with tray/clock/show-desktop, Kickoff launcher UI, KRunner overlay, desktop icons, lock screen, quick settings, overview, taskbar, desktop widgets. |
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
`ude-input-queue`, `ude-compositor`, `ude-framebuffer`, `ude-kde-style`,
`ude-terminal`, `ude-platform-file-manager`, `ude-plasma-desktop`,
`ude-shell-features`, `ude-system-experience`, `ude-customization`,
`ude-multitasking`, `ude-mem-discovery`, `ude-rtc`, `ude-utrash`,
`ude-windows`, `ude-end-to-end`). Tests exercise the real C11 desktop modules
through the host platform adapter.

The `ude-kde-style` suite covers the Breeze theme values/default, Kickoff
launcher categories/favourites/search/Leave logic, KRunner app/action/file
ranking and selection, task-manager window list/activate/minimise/close, and a
host desktop integration run (Alt+Space KRunner, panel clicks, Kickoff typing,
Leave lock). It also writes host-rendered PPM screenshots to the test build
directory (`ude_kde_kickoff.ppm`, `ude_kde_krunner.ppm`,
`ude_kde_desktop.ppm`).

## Starting and verifying the guest desktop

```sh
cmake -S . -B build && cmake --build build --parallel
ctest --test-dir build --output-on-failure
./tools/build-ude.sh
export REUNIX_MATERIALS=/path/to/reunix-materials
./tools/build-reunix-image.sh
./tools/run-qemu.sh --profile headless --timeout 45
```

`tools/build-reunix-image.sh` installs `/bin/ude` on `/usr` and adds
`/usr/bin/ude </dev/console >/dev/console 2>&1` to `/etc/rc` and `/.profile`,
so UDE auto-starts on boot (it shows the Account Setup overlay on a fresh
image; root/root logs in). QEMU boot was verified with QEMU 11.2.0 on
`reunix-0.0.4-x86.img`; screenshots and the exact commands are recorded in
`docs/screenshots/README.md`.

Guest/QEMU desktop verification requires the untracked V7/x86 baseline image
(`reunix-materials/extracted/v7x86-vm/v7x86-0.8a-vm/hd0.img`); the harness
reports **BLOCKED** when those materials are absent.

## Explicitly out of scope

- UDE itself does not depend on X11, MATE, GTK, GLib, cairo, D-Bus, or the
  custom True Unix sysroot shims in `os/user/` (ADR-002); they are not part of
  the UDE build. The V7 image additionally installs the W2 X11 stack
  (`/usr/bin/Xorg`, `libX11`, `/usr/bin/xwatch`) described above, which is
  built from the same `os/user/` sysroot tree but is never required for UDE to
  start or run.
- Microwindows/Nano-X (`gui/mw/`, the removed `mw_ude.c` adapter, and the
  V7 compatibility headers used only by that prototype) is archived reference
  code and is not restored into the default build.
- Non-IA-32 targets and architecture abstraction layers.
