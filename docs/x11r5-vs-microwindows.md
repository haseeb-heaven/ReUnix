# X11R5 vs Microwindows (pinned 77c9a3559098ab9516b1dd84b3307147e94e0486)

| Area | X11R5 SVR4.2 | Microwindows |
| --- | --- | --- |
| Drawing API | Xlib protocol to a server | GDI calls (`Gd*`) in `src/engine` |
| Windowing | client/server, IPC | in-process `mwin`; Nano-X optional |
| Widgets | Xt + Xaw + Xol (mature, 1980s) | `mwin` Win32-style controls |
| Fonts | server-side BDF/PCF | built-in bitmap + optional FreeType |
| Display driver | DDX (VGA port I/O in `sdd/vga256`) | `SCREENDEVICE` in `src/include/device.h` |
| Kernel needs | sockets/STREAMS, select, timers | malloc/time/file only for in-process use |
| Input | server os + X keyboard/mouse | injectable via `MwDeliverKeyboardEvent`/`MwDeliverMouseEvent` |
| Build | Imake `make World` | Makefile/config system |
| App ecosystem | large but all needs a server | small |
| Licence | X Consortium MIT mixed with USL proprietary notices | MPL 1.1 or GPL 2.0 |

Recommendation: **option 2 - keep Microwindows** as the graphics/widget core behind the
UDE adapter. X11R5 is a full display system that would compete with UDE's ownership and
needs kernel facilities ReUnix does not have. Native UDE graphics remain the shell.
