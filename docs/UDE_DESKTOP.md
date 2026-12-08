# UDE / ReUnixUI desktop environment

UDE (Unix Desktop Environment), shipped as ReUnixUI, is the graphical desktop
layer that runs above the Research Unix V7 userland. It is ReUnix project code,
not part of the historical Unix V7 source, and it is not authored by Dennis M.
Ritchie or Ken Thompson.

## Design constraints

- C11 only; no C++, Rust, scripting runtime, or dynamic frameworks.
- Uses the existing V7 process model (`fork`, `exec`, `wait`), file descriptors,
  TTY interfaces, and filesystem semantics.
- No modern shared memory, `mmap`, or windowing protocol is assumed. The desktop
  is one process that renders into `/dev/fb0` and reads `/dev/mouse` and
  `/dev/kbd` through the ReUnix IA-32 drivers.
- Existing V7 commands stay available; the desktop is a front end, not a
  replacement userland.
- The same sources build twice: as an IA-32 V7 a.out program
  (`tools/build-ude.sh`) and as a hosted macOS/Linux preview and test binary
  (`gui/ude/CMakeLists.txt`).

## Layers

```text
applications   UApps, UGames, UEditor, UFiles, UTerminal, monitor, settings
shell          desktop.c: panel, dock, launcher, menus, overlays, widgets
window system  wm.c (stacking, focus, snapping, workspaces), compositor.c
graphics       fb.c, font.c, icons.c, theme.c
platform       platform_v7.c (/dev/fb0, V7 syscalls) or platform_host.c
```

## Desktop shell features

- Top panel with application menu, workspace switcher, active window title,
  notification and clipboard tray buttons, user and clock display.
- Bottom dock with the ReUnix launcher, quick-launch buttons, live window list,
  search button, and quick-settings button.
- Start menu and a consolidated application menu driven by the shared app
  catalog (`catalog.c`), plus right-click desktop and window context menus.
- Desktop icon grid with drag, selection, and double-click launch.
- Desktop widgets (`widgets.c`): Clock, System Monitor, Search, and Notes.
  Widgets render on the wallpaper, can be dragged, and are configured from the
  Settings centre. The Notes widget is an editable sticky note.
- Overlays: Activities overview (click a thumbnail to focus it), quick settings
  (native toggles, theme cycling, night light), notification centre (mark read,
  clear, do-not-disturb, dismiss), clipboard history (click to restore),
  search panel, task switcher (Alt+Tab), lock screen, and sign-in / account
  setup. Notification toasts appear above the dock and open the centre when
  clicked. The lock screen requires the signed-in account's password and
  swallows input while active.
- Six workspaces, window snapping, show-desktop, maximize, minimize, and
  fullscreen through the window manager.

## Themes

`theme.c` exposes a registry of eight built-in palettes: Midnight and Paper
(the historical UDE defaults), Breeze, Breeze Dark, Nord, Solarized Light,
Dracula, and High Contrast. Themes are complete `ude_theme` records, selected in
Settings, persisted in `/etc/reunix_prefs_<user>`, and applied to the desktop,
window manager, and compositor together.

## Settings centre

`Unix - Settings` is a tabbed window with six pages:

| Page | Working controls |
| --- | --- |
| Appearance | quick dark/light style, full theme gallery, wallpaper, icon visibility, clock format |
| Desktop | top panel, bottom dock, desktop icons, clock format, reduced motion, Show Desktop |
| Widgets | enable/disable each desktop widget |
| Input | pointer speed, reduced motion, keyboard shortcut reference |
| Session | switch account, lock, sign out, exit to the V7 console |
| About | version, platform, attribution, theme/widget/workspace state |

Preferences are stored as `key=value` lines by `desktop_save_user_prefs` and
read back when a user session starts.

## Build and test

Hosted build and unit tests:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

IA-32 V7 userland binary:

```sh
sh tools/build-ude.sh        # -> build-x86/ude (a.out magic 0407)
```

Bootable image and QEMU run:

```sh
make x86-image
make run-x86
```

The UDE test suites (`tests/ude`) cover the framebuffer, compositor, window
manager, input queue, terminal, file manager, desktop shell, customization, and
the Plasma-style desktop additions (theme registry, widgets, task switcher,
tray, Settings pages). `docs/evidence/ude-qemu-desktop-ocr.txt` records text
decoded from a QEMU boot of the IA-32 image, where the desktop shell, panel,
dock, widgets, terminal, and file manager were all running.
