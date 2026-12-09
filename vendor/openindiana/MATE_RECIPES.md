# OpenIndiana `oi-userland` MATE Packaging & Patch Reference

- **Upstream Repository:** `https://github.com/OpenIndiana/oi-userland`
- **Pinned Commit SHA:** `11542df1d0640f60bc72d300c2108ae1c5957ea9`
- **Local Sparse Checkout:** `reunix-materials/third_party/openindiana/oi-userland/` (gitignored, fetched via `tools/fetch-openindiana-mate.sh`)
- **Architectural Boundary:** OpenIndiana (`oi-userland`, CDDL + upstream GPL/LGPL/MIT) is used strictly as an architectural and non-Linux porting reference. ReUnix retains its AT&T / Bell Labs True Unix kernel and userland rather than replacing them with illumos.

## MATE Packages & SVR4/Non-Linux Patches Found (`components/desktop/mate/`)

| Package | Patches in `patches/` | Key Non-Linux / True Unix Porting Lesson |
| --- | --- | --- |
| `marco` | `01-nimbus-by-default.patch`, `02-window-props.c.patch` | Theme default + X11 window property handling |
| `caja` | `01..15-timeslider-*.patch` | Timeslider ZFS integration (skip ZFS-only patches on True Unix) |
| `caja-extensions` | `01-open-terminal-home.patch` | Default terminal working directory |
| `mate-panel` | `01-launch-menu-indiana.patch` | Branded launch menu layout overlay |
| `mate-session-manager` | `01-suspend-hibernate.patch`, `02-disable-systemd-in-gsm.patch` | **Crucial:** disables Linux `systemd-logind` dependency |
| `mate-desktop` | `01-branding.patch`, `02-xrandr-probing.patch`, `03-background.patch`, `04-default-theme.patch` | ReUnix branding, XRandR fallback, wallpaper/theme defaults |
| `mate-control-center` | `02-keybinding-caps-lock.patch`, `03-remove-pkexec.patch`, `04-passwd-pty.patch`, `05-additional-pam-errors.patch`, `06-no-time-admin.patch` | Removes `pkexec`/systemd-timedated; uses PTYs for `passwd` |
| `mate-settings-daemon` | `gnome-settings-daemon-14-libXi.patch` | X11 `libXi` input adaptation |
| `mate-terminal` | `01-increase-nofds.patch` | Requires working PTYs and sufficient per-process FD limit (`NOFILE`) |
| `mate-system-monitor` | `01-mem_used.patch`, `02-no-polkit-policy.patch` | Non-Linux memory accounting + polkit removal |
| `mate-power-manager` | `01..10-*` (`04-no-polkit.patch`, `10-no-polkit-policy.patch`, ...) | Removes Linux polkit/UPower assumptions |
| `mate-screensaver` | `01-def-environ.patch`, `02_pam-helper.patch`, `background-image.patch` | Environment sanitization & auth helper |
| `mate-themes` | `01-greenlaguna-vte-background.patch` | VTE/GTK3 theme CSS compatibility |
| `mate-utils` | `01-zfs.patch`, `03-gcc5.patch` | Compiler fixes |
| `engrampa` | `02-gcc-5.patch` | Compiler fixes |
| `mate-common` | `01-mate-autogen.patch` | Autotools build macro compatibility |
| `mate-applets` | `01-make-multiload-network-available.patch`, `02-make-multiload-network-available-part2.patch` | Network/system telemetry adaptation |
| `atril`, `mate-calc`, `mate-menus`, `mate-notification-daemon`, `mate-backgrounds`, `mate-icon-theme`, `mozo`, `libmatekbd`, `libmatemixer`, `libmateweather`, `mate-media` | `none` | Build cleanly once GLib/GTK3/X11/D-Bus sysroot deps exist |

## Mapped True Unix Infrastructure Priorities

1. **Already QEMU-verified on True Unix IA-32:** `ELF32 ET_EXEC` (`os/kernel/sys/sys1.c`), IA-32 page-table `mmap`/`munmap`/`mprotect` (`os/kernel/sys/sys_mmap.c`), `AF_UNIX` `SOCK_STREAM` & `SOCK_DGRAM` + `SO_PEERCRED` (`os/kernel/sys/sys_socket.c`), `poll()` multiplexing (`os/kernel/sys/sys_poll.c`).
2. **Next required from True Unix kernel/sysroot:** Pseudo-terminals (`/dev/ptmx` / `/dev/pts/*` for `mate-terminal` and `mate-control-center`), ELF32 `PT_INTERP` dynamic linker (`ld.so.1`) + shared objects, POSIX threads (`pthread_create`/mutex/TLS), and `X.Org` + offline `D-Bus` + `GLib` + `GTK 3`.
