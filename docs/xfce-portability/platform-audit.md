# ReUnix platform audit (UDE)

- Target: ReUnix V7/x86, IA-32, single-process UDE desktop.
- Framebuffer: `/dev/fb0`, 1280x720x32 typical; UDE internal formats RGB888/RGB565.
- Graphics: `gui/ude/fb.c` (rect fill/blend/gradient, 5x7 bitmap font, PPM output), `font.c`, `icons.c`, `theme.c`, `style.c`.
- Compositing: `compositor.c`; damage-clipped window frames, wallpaper cache, software cursor patches.
- Windows: `wm.c` (16 windows, 6 workspaces, stacking, focus, snap, min/max/fullscreen, title-bar hits).
- Input: `/dev/mouse`, `/dev/kbd` raw PS/2 events through `platform_v7.c`.
- Processes: V7 `fork`/`exec`/`wait` via `ude_terminal_window_run_command`; GUI apps are in-process.
- Filesystem: V7 `open/read/write/stat/creat/unlink`, directory reads; no `opendir` assumptions.
- IPC: V7 pipes only; no sockets, shared memory or mmap.
- Memory: freestanding libc `malloc/free/realloc`; no virtual-memory services beyond V7.
- Persistence: `/etc/reunix_prefs_<user>` key=value files; `/etc/reunix_users`.
- Terminal: native terminal windows running the original V7 `/bin/sh`.
- Existing apps: files, terminal, editor, settings, monitor, games, paint, clock, calculator, image viewer, trash.
- Absent: X11, Wayland, GTK, GLib, D-Bus, systemd, dynamic linking.
