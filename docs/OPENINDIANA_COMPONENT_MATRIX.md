# OpenIndiana Component & MATE Integration Matrix

| Component | Upstream Revision / Source | Compilation | QEMU Runtime | Notes |
| --- | --- | --- | --- | --- |
| `oi-userland` MATE recipes | `11542df1d0640f60bc72d300c2108ae1c5957ea9` | N/A (recipes) | N/A | Documented in `vendor/openindiana/MATE_RECIPES.md` |
| Official MATE upstream (18 repos) | `vendor/mate/UPSTREAM_MANIFEST.md` | Blocked on sysroot | Not yet booted | `./tools/build-mate-upstream.sh` reports missing `pkg-config` deps |
| ReUnix Native ELF32 `ET_EXEC` | `os/kernel/sys/sys1.c` | Yes | `PASS kernel-elf32-exec` | Executes static IA-32 ELF32 directly |
| ReUnix Native `ET_DYN` (`dlopen`) | `os/user/v7_dl.c` | Yes | `PASS kernel-elf-dlopen` | Loads & relocates `/usr/lib/libutest.so` |
| ReUnix `AF_UNIX` + `poll()` + `pty` | `os/kernel/sys/` + `reunix/pty.c` | Yes | `PASS` (3 QEMU suites) | `SOCK_STREAM`/`DGRAM`, `SO_PEERCRED`, `/dev/ptym0..3` |
| ReUnix `upkg` + `usvc` + `dbus-daemon` | `os/user/cmd_*.c` | Yes | `PASS` (2 QEMU suites) | 100% offline (`-nic none`) |
| X.Org Server / `GLib` / `GTK 3` | Upstream missing in sysroot | No | No | Blocked until 3 GiB VA space + full POSIX `libc.so` |
