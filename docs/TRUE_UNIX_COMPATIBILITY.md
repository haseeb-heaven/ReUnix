# True Unix Compatibility & Architectural Assessment

## Implemented & QEMU-Verified Kernel/Userland Interfaces

- **Executable Loading:** Native IA-32 `ELF32` `ET_EXEC` (`os/kernel/sys/sys1.c`) + user-space `ET_DYN` `v7_dlopen`/`v7_dlsym` (`os/user/v7_dl.c`).
- **Virtual Memory & Sync:** `mmap`/`munmap`/`mprotect` (`MAP_PRIVATE` + `MAP_SHARED` refcounting) + `sys_futex` (`os/kernel/sys/sys_mmap.c`, `os/user/v7_pthread.c`).
- **Local IPC & Multiplexing:** `AF_UNIX` `SOCK_STREAM` & `SOCK_DGRAM`, `socketpair`, `shutdown`, `SO_PEERCRED` (`os/kernel/sys/sys_socket.c`), `poll()` (`os/kernel/sys/sys_poll.c`), offline `dbus-daemon` (`os/user/cmd_dbus_daemon.c`).
- **Terminals & Security:** Pseudo-terminals `/dev/ptym0..3` & `/dev/ptys0..3` (`os/kernel/reunix/pty.c`), UID/GID/sticky-`/tmp`/link-ownership/root-`mount` hardening (`PASS kernel-security-guard`).

## Critical Remaining Architectural Gap for X.Org + GLib + GTK 3 + MATE

- **4 MiB User Address-Space Ceiling (`os/kernel/sys/utab.c`):** The current V7/x86 MMU uses a single 1024-entry user page table (`upt[1024]`, 4 MiB total virtual space). Linking and running `X.Org`, `GLib`, `GTK 3`, `Caja`, `Marco`, and `MATE Panel` concurrently requires expanding `utab.c` to multi-page-table 2-level IA-32 page directories (up to 3 GiB user VA), `PT_INTERP` (`ld.so.1`), full POSIX `libc.so` + `libpthread.so`, and TCP/IP networking (`Issue #53`).
