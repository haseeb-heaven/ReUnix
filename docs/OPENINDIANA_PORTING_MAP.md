# OpenIndiana Porting Map for True Unix

- **OpenIndiana reference checkout:** `OpenIndiana/oi-userland` (`11542df1d0640f60bc72d300c2108ae1c5957ea9`) in `reunix-materials/third_party/openindiana/oi-userland/`
- **AT&T SVR4.2 reference checkout:** `calmsacibis995/usl-svr42` (`fe51183e3855ff974c1d0ecd38b8e9e00896ca36`) in `reunix-materials/third_party/usl-svr42/`

| OpenIndiana Component | OpenIndiana Path | True Unix Destination / Equivalent | Status |
| --- | --- | --- | --- |
| MATE Packages (29 modules) | `components/desktop/mate/*` | `reunix-materials/third_party/mate/*` + `mate/branding/applications/*.desktop` | Source pinned (`18/18`); awaiting X11/GTK3 sysroot |
| SMF Service Management | `illumos-gate` SMF | `os/user/cmd_usvc.c` (`/usr/bin/usvc`) | Implemented & QEMU tested (`PASS kernel-os-services`) |
| IPS Package Management (`pkg5`) | `OpenIndiana/pkg5` | `os/user/cmd_upkg.c` (`/usr/bin/upkg`) | Implemented & QEMU tested (`PASS kernel-os-services`) |
| D-Bus Local IPC | `components/sysutils/dbus` | `os/user/cmd_dbus_daemon.c` (`/usr/bin/dbus-daemon`) | Offline wire daemon QEMU tested (`PASS kernel-dbus-offline`) |
| PTY / Console Support | `illumos-gate` `ptm`/`pts` | `os/kernel/reunix/pty.c` (`/dev/ptym*`, `/dev/ptys*`) | Implemented & QEMU tested (`PASS kernel-pty`) |
| Dynamic Linker (`ld.so.1`) | `illumos-gate` `rtld` | `os/user/v7_dl.c` (`v7_dlopen`/`v7_dlsym`) | `ET_DYN` loader QEMU tested (`PASS kernel-elf-dlopen`); `PT_INTERP` pending |
