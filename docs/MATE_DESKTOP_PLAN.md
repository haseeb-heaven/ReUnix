# ReUnix — Real MATE Desktop over AT&T True Unix Plan

## Core Architectural Mandate

- **OS Foundation:** Strictly **AT&T / Bell Labs True Unix** only (**Research Unix V7 / V8 / V10**, **UNIX System III**, **UNIX System V / SVR2 / SVR4 / SVR4.2**). No Linux kernel, no BSD, no illumos.
- **Desktop Environment:** Real upstream **MATE Desktop** (`https://github.com/mate-desktop`) only. Custom Microwindows/UDE has been removed from this branch and archived in release [`v0.0.3-mwm-alpha`](https://github.com/haseeb-heaven/ReUnix/releases/tag/v0.0.3-mwm-alpha) (`reunix-0.0.3-mwm-alpha.iso`).
- **Source Catalog:** See [docs/UNIX_SOURCES.md](UNIX_SOURCES.md) for all 10 upstream AT&T / Bell Labs True Unix source repositories.

## Upstream MATE Component & Hybrid Branding Map

| Upstream MATE Component | Repository | ReUnix Branded Name | Role |
|---|---|---|---|
| `mate-panel` | `mate-desktop/mate-panel` | `UPanel` | Top/bottom desktop panel & menu |
| `marco` | `mate-desktop/marco` | `UWindowManager` | X11 window manager |
| `mate-desktop` | `mate-desktop/mate-desktop` | `UDesktop` | Shared desktop library & background |
| `mate-session-manager` | `mate-desktop/mate-session-manager` | `USession` | Session lifecycle & autostart |
| `mate-control-center` | `mate-desktop/mate-control-center` | `USettings` | Appearance, input & system prefs |
| `mate-settings-daemon` | `mate-desktop/mate-settings-daemon` | `USettingsDaemon` | Theme/font/input settings daemon |
| `caja` | `mate-desktop/caja` | `UFiles` | File manager |
| `pluma` | `mate-desktop/pluma` | `UEditor` | Text editor |
| `mate-terminal` | `mate-desktop/mate-terminal` | `UTerminal` | Terminal emulator (runs AT&T Unix shell) |
| `mate-system-monitor` | `mate-desktop/mate-system-monitor` | `UMonitor` | Process, CPU, memory & disk monitor |
| `eom` | `mate-desktop/eom` | `UViewer` | Image viewer |
| `atril` | `mate-desktop/atril` | `UDocumentViewer` | PDF & document viewer |
| `engrampa` | `mate-desktop/engrampa` | `UArchive` | Archive manager (`tar`, `compress`, `cpio`) |
| `mate-calc` | `mate-desktop/mate-calc` | `UCalculator` | Scientific calculator |
| `mate-utils` | `mate-desktop/mate-utils` | `UScreenshot` / `UDiskUsage` | Screenshot & disk usage utilities |
| `mozo` | `mate-desktop/mozo` | `UMenuEditor` | Application menu editor |

## Honest Bring-Up Roadmap (AT&T SVR4 -> X11 -> GTK 3 -> MATE)

The current IA-32 AT&T Unix image builds, passes CTest, and boots in QEMU to a Unix shell, but **real upstream MATE Desktop cannot run until the AT&T SVR4 runtime prerequisites below are brought up in order**:

1. **Phase 1 — AT&T SVR4 Kernel & ELF Userland:** Integrate SVR4/SVR4.2 primitives (`calmsacibis995/svr4-src`, `calmsacibis995/usl-svr42`) for ELF dynamic linking (`ld.so`), `mmap()`/`munmap()`, shared libraries (`.so`), `AF_UNIX` stream sockets, and POSIX threads (`libpthread`).
2. **Phase 2 — Display & IPC Stack:** Port X.Org X11 server (`Xorg` + VBE/framebuffer driver), `libX11`, `libXext`, `libXrandr`, `D-Bus`, and `dconf` against AT&T SVR4 interfaces.
3. **Phase 3 — GTK 3 Stack:** Port `zlib`, `libffi`, `GLib`/`GObject`/`GIO`, `freetype`, `fontconfig`, `cairo`, `pango`, `harfbuzz`, `gdk-pixbuf`, and `GTK 3`.
4. **Phase 4 — MATE Desktop Build & Hybrid Integration:** Build upstream `mate-desktop` components natively for AT&T SVR4, apply ReUnix branding (`UFiles`, `UEditor`, `UTerminal`, `UMonitor`, etc.), and validate end-to-end in QEMU.
