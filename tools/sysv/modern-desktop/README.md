# ReUnix Desktop 1.0 (modern C desktop for AT&T SVR4.2 / X11R5)

Native C (C89-compatible C11 subset, builds with gcc 2.95.3 in the guest) Xlib desktop for the
AT&T UnixWare 1.0 (SVR4.2) track. No GTK, no Qt, no C++.

- `rd.h` / `rd_ui.h` — types and interfaces.
- `rd_gfx.c` — 8-bit PseudoColor palette (48-step gray ramp, 5x5x5 cube, 39 accent colours), RGB
  raster canvas, SDF rounded rectangles/circles/lines/triangles, shadows, procedural icons, FreeType
  Type 1 glyph cache and anti-aliased text, Bayer-dithered XImage blit.
- `rd_apps.c` — built-in Files browser, Text Editor (Ctrl+S save), System Info.
- `rd_desktop.c` — wallpaper, desktop icons, panel, dock, Applications menu, reparenting WM, focus,
  move/maximize/minimize/close, task list, input dispatch, clock, xterm/vi/ed launchers.
- `xprobe.c` — X11 server/extensions/visual probe used for the ceiling evidence.
- `ftconfig.h`, `ftmodule.h` — minimal FreeType 2.1.10 configuration (Type 1 + PS helpers + smooth
  rasterizer). FreeType is fetched/built by `../stage9-fetch.sh` and `../stage9-guest-build.sh`.

## ReUnix Desktop 1.0 Preview app suite

- `rd_suite.c` — Image Viewer (PPM P6/P3 with scaling), Archive Manager (tar / cpio / compress
  listing), Disk Usage (`df -k` + `du -sk`), System Monitor (SVR4 `sysinfo` CPU ticks/kernel
  counters, `ps -ef` list, Kill PID) and Settings (wallpaper / accent, saved to
  `/work/reunix/desktop.conf`).
- `rd_suite2.c` — Package Manager (offline repo `/work/reunix/repo`, MANIFEST FNV-1a install,
  verify and rollback under `/work/reunix/pkg`), Menu Editor (show/hide entries, live menu update,
  `/work/reunix/menu.conf`) and the Clock & Calendar / Calculator helpers.
- `rd_desktop.c` — pointer cursor (`XC_left_ptr`, bitmap fallback), 4 workspaces with panel
  switcher and Ctrl+Alt+Left/Right, Alt+Tab window cycling, `rd_notify` toasts, root screenshot
  action (`/work/reunix/screenshots/shot-*.ppm`) and Files copy/paste/rename/delete/permission
  actions.
