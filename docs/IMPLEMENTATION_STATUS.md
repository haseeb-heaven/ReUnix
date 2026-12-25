# Implementation Status

Baseline audited: `8e442b46e4600adbf13eaa76da4b8279f077fa6f` (merged with `origin/develop` in `integration/v7-baseline` at `c58d35c`).

**Status definitions used here**

- **IMPLEMENTED+TESTED** — code exists and the test was executed in this audit, or a reproducible test target exists with stored passing evidence that this audit verified.
- **IMPLEMENTED UNTESTED** — code and (usually) a test runner exist, but this audit did not execute the test; no complete raw log is stored in the repo, or the test depends on untracked image inputs. Recorded claims in docs are noted but not promoted to PASS.
- **PARTIAL** — a bounded subset exists and is verified, with explicitly listed missing work.
- **NOT PRESENT** — no implementation at the baseline tip.

QEMU was present on this host (`/opt/homebrew/bin/qemu-system-i386`), but the QEMU/boot evidence run is owned by the parallel boot-evidence thread. This audit ran host CMake/CTest on the merged baseline (`16/16` passed, `13.55 s`) and the provenance script (failed, see below). Do not read "IMPLEMENTED UNTESTED" as a failure; it means this audit has not re-verified it.

| Subsystem | Status | Implementation evidence (paths) | Test / evidence evidence | Gaps / notes |
|---|---|---|---|---|
| **Boot** | IMPLEMENTED UNTESTED | `os/kernel/conf/mch.S`, `os/kernel/linker.ld`, `os/kernel/conf/c.c`, `tools/build-kernel.sh`, `tools/build-v7-userland.sh`, `tools/build-reunix-image.sh`, `tools/build-reunix-iso.sh`; historical boot loader from Nordier V7/x86 | 17 scripts under `tests/kernel/run-qemu-*.sh`; recorded image-boot claim in `docs/BOOTABLE_IMAGE.md`, `docs/evidence/mw-qemu-e2e-log.txt` (4-line log from an older Microwindows image) | Image build requires untracked `reunix-materials/extracted/v7x86-vm/.../hd0.img` and `.../boot`; no clean-clone reproduction yet. Parallel build thread owns fresh boot proof. |
| **Kernel core** | IMPLEMENTED UNTESTED | `os/kernel/` (77 files, C11-modernized V7/x86 from `feat/mate-att-unix`): `os/kernel/sys/{main,sysent,trap,clock,subr}.c`, `os/kernel/dev/*`, `os/kernel/reunix/*`; historical `kernel/` (81 files, untouched) | `tests/kernel/run-qemu-elf32-test.sh`, `run-qemu-security-tests.sh`, `run-qemu-os-services-test.sh`; `docs/TRUE_UNIX_AUDIT.md` §5–6 claims syscall table (V7 slots + 45/49/50/57/58/62/63) | Kernel sources present; recorded PASS claims are not raw logs in the repo. `HISTORICAL_CHANGES.md` records each behaviour change. |
| **Memory** | IMPLEMENTED UNTESTED | `os/kernel/sys/sys_mmap.c` (`mmap`/`munmap`/`mprotect`, `MAP_SHARED` refcount, `sys_futex`), `os/kernel/sys/utab.c` (64 MiB VA via `pdir[1..15]`), `os/kernel/h/param.h` (`MAXMEM`), `os/kernel/sys/malloc.c`, `os/kernel/sys/alloc.c` | `tests/kernel/run-qemu-mmap-test.sh`, `run-qemu-thread-test.sh`; host tests `tests/svr4/test_svr4_vm.c` (`svr4-vm` — passed in host CTest) | Host SVR4 VMA validator is separate from kernel VM; QEMU mmap/thread runs not re-executed. V7 swap/limits still model the era. |
| **Process / execution** | IMPLEMENTED UNTESTED | `os/kernel/sys/{sys1,sysent,trap,slp,text,sig,clock}.c`; native ELF32 `ET_EXEC` loader + `PT_INTERP` in `os/kernel/sys/sys1.c`; `os/user/{v7_dl.c,v7_pthread.c,ldso.c,ldso_crt0.S}`; `os/kernel/sys/sys4.c` kill/setprio guards | `tests/kernel/run-qemu-elf32-test.sh`, `run-qemu-dlopen-test.sh`, `run-qemu-ptinterp-test.sh`, `run-qemu-thread-test.sh`, `run-qemu-pty-test.sh`; host `tests/svr4/test_svr4_elf.c` (`svr4-elf` passed) | No scripted QEMU run in this audit; shared-library/thread implementation is custom (not upstream glibc/pthread). |
| **Filesystem** | IMPLEMENTED UNTESTED | V7 filesystem in `os/kernel/sys/{iget,nami,rdwri,pipe,subr}.c`, `os/kernel/dev/{bio,hd}.c`; `src/tools/v7fs_tool.c`; protected path logic in `os/kernel/sys/{main,sys2,sys3,sys4}.c`; `tools/build-reunix-image.sh` installs nodes via `v7fs_tool` | Host `tool-v7fs` test (passed); `tests/kernel/run-qemu-security-tests.sh`; `docs/SECURITY_AUDIT.md` QEMU table | QEMU security run not re-executed. Trash/restore lived in the removed Microwindows desktop; not in baseline. Root/link/sticky rules implemented in kernel. |
| **Drivers** | IMPLEMENTED UNTESTED | `os/kernel/reunix/dev_fb.c` (char 8 `/dev/fb0`), `dev_input.c` (`/dev/mouse`, `/dev/kbd`), `pty.c` (`/dev/ptym0..3`, `/dev/ptys0..3`), `os/kernel/dev/sc.c`, `dev/sr.c`, `dev/hd.c`, `os/kernel/conf/c.c`; historical remaining drivers in `kernel/dev/` | `tests/kernel/run-qemu-pty-test.sh`, `run-qemu-x11-test.sh`, `run-qemu-security-tests.sh`; `docs/evidence/ude-qemu-desktop-ocr.txt` notes framebuffer/PS2 decoding in an earlier model | QEMU framebuffer/input/pty tests not re-executed; no NIC driver, no USB, no modern storage. `mch.S` IRQ12/IPL edits recorded in `HISTORICAL_CHANGES.md`. |
| **Userland / libc** | IMPLEMENTED+TESTED | `os/user/{v7_libc.c,v7_syscalls.S,v7_crt0.S,posix_shim.c,v7_dl.c,v7_pthread.c}`; `user/commands/` (26 C11 commands: `cut`, `paste`, `head`, `tail`, `fold`, `expand`, `unexpand`, `fmt`, `xargs`, `dirname`, `printenv`, `strings`, `seq`, `printf`, `id`, `groups`, `vmstat`, `renice`, `ps`, `mk`, `useradd`, `userdel`, `hoc`, `cpio`, `compress`, `tput`, plus sources); `userland/v10/{libcurses,libtermlib}`; historical `userland/` 416 files | **Verified in this audit:** `ctest` 1–16 all passed, including `reunix-accounts`, `v10-userland-commands`, `vendor-v7-sources`, `v10-curses`, `umonitor-*`, `svr4-*`, `desktop-registry`, `tool-*` | `verify-provenance.sh` FAILS (exit 1) because `userland/v10` is flagged as untracked historical files — see below. V10 snapshot is fetched locally, not redistributed. |
| **Networking** | PARTIAL | `os/kernel/sys/sys_socket.c` (`AF_UNIX` stream/dgram, `socketpair`, `SO_PEERCRED`; `AF_INET` loopback only), `os/kernel/sys/sys_poll.c`, `os/kernel/h/file.h`, `os/user/posix_shim.c` (`inet_addr`, sockaddr translation) | `tests/kernel/run-qemu-socket-test.sh`, `run-qemu-inet-test.sh`, `run-qemu-poll-test.sh`, `run-qemu-dbus-test.sh`, `run-qemu-libdbus-test.sh`; `docs/TRUE_UNIX_AUDIT.md` §6 labels #53 loopback only | No TCP/IP protocol stack, no NIC/Ethernet driver, no STREAMS, no SVR4 networking import; `vendor/usl-svr42` not in repo. Loopback only. |
| **Security** | PARTIAL | Kernel: `os/kernel/sys/{sys2,sys3,sys4,main}.c` (protected inodes/entries, sticky dirs, link ownership, superuser mount/umount, kill guard, setprio); userland auth: removed desktop had `mw_auth.c` on hybrid, not at baseline; `tests/kernel/security_guard.c`; `docs/SECURITY_AUDIT.md` | Host `reunix-accounts`, `v10-userland-commands` passed; QEMU `run-qemu-security-tests.sh` exists; `docs/SECURITY_AUDIT.md` marks #54 partially complete and lists open items | Open: interactive lock/logout/user switching, supplementary groups, full syscall audit/fuzzing, boot integrity, password rotation tools wired to desktop. Kernel memory safety is limited by V7 segmentation. |
| **Desktop (primary UDE)** | NOT PRESENT | Baseline `gui/` contains only `.gitkeep`; UDE was removed before `feat/mate-att-unix`. Last intact UDE code: `gui/ude/` on `feat/modern-ude` (80 files) / `feat/v10-userland` (62); Microwindows UDE `gui/mw/` on `feat/att-unix-hybrid-desktop` (64) | Removed UDE branch tests: `tests/ude/...`; removed Microwindows branch tests: `tests/mw/...` (host) | Must be restored under the feature-branch flow per ADR-002; not buildable from baseline today. |
| **Desktop (reference-only MATE/X11 shims)** | PARTIAL | `os/user/lib{glib,gtk3,x11,cairo,pango,gdkpixbuf,dbus,dconf}_trueunix.c`, `os/user/{cmd_xorg.c,cmd_dbus_daemon.c,cmd_gtk3test.c,...}`, `os/user/sysroot/include/*` (custom headers), `src/desktop/app_registry.c`, `mate/branding/*`; upstream MATE fetched only to ignored `reunix-materials` | `tests/kernel/run-qemu-{sysroot,x11,glib-cairo,gtk3,libdbus,dbus}-test.sh` exist; host `tests/svr4/*`, `tests/desktop/test_app_registry.c` passed; `docs/MATE_BRINGUP_HANDOFF.md` says upstream `mate-desktop` does not compile | Not upstream MATE; no MATE binary built or booted; custom Xorg/dbus shims; reference-only per ADR-002, not default image. |
| **Tests (host)** | IMPLEMENTED+TESTED | CMake `add_test` for 16 targets across `tests/{vendor,tools,v10,svr4,desktop}`, `system-monitor/`, `tests/commands/*.sh` | **This audit:** configure/build/ctest on `integration/v7-baseline` → `100% tests passed, 0 tests failed out of 16` | One test (`vendor-v7-sources`) passes while the separate CI step `tools/verify-provenance.sh` fails — CI will be red at the provenance step. |
| **Tests (QEMU)** | IMPLEMENTED UNTESTED | 17 runner scripts under `tests/kernel/run-qemu-*.sh` plus `tests/kernel/security_guard.c` | Scripts are self-checking (grep for `REUNIX_*_OK`, exit 0/1); `docs/TRUE_UNIX_AUDIT.md` §8 lists PASS results; `docs/evidence/` has only stale Microwindows-era evidence | Not re-executed here; depend on untracked image/materials; parallel boot thread owns fresh evidence. Do not cite recorded doc claims as independently verified. |

## Known verification failures / blockers at baseline

1. **`tools/verify-provenance.sh` exits 1** on the merged baseline:
   ```text
   error: untracked or missing files in historical directories:
       userland/v10/include/curses.h
       userland/v10/include/termlib.h
       userland/v10/libcurses/curses.c
       userland/v10/libtermlib/termlib.c
   ```
   This is a tooling/scan-boundary defect introduced with the V10 userland work; it blocks the CI provenance step.
2. **Reproducible image build requires ignored materials**: `tools/build-reunix-image.sh` reads `reunix-materials/extracted/v7x86-vm/v7x86-0.8a-vm/hd0.img` and `.../boot`. No fetch/verify script for those V7/x86 materials is in `tools/`.
3. **No primary desktop at the baseline tip**: UDE and Microwindows trees are absent from `8e442b4`; restoring the chosen UDE direction is a Day 2 task.
4. **Upstream MATE is not functional**: `docs/MATE_BRINGUP_HANDOFF.md` documents incomplete compilation of `mate-desktop`; only the custom sysroot shims and `mate-common` pass some steps.
5. **Recorded evidence is stale relative to the branch**: `docs/evidence/ude-*.png` and `mw-qemu-e2e-log.txt` describe the removed Microwindows desktop, not the baseline code.

## Verified commands (reproducible on this host)

```sh
# On integration/v7-baseline (8e442b4 + origin/develop merge)
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
# Result: 100% tests passed, 0 tests failed out of 16 (13.55 s)

./tools/verify-provenance.sh
# Result: exit 1 (4 userland/v10 files)
```
