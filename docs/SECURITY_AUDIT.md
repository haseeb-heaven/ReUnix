# ReUnix security audit

Working audit for issue #54 (OS security, safety and filesystem integrity).
The historical V7 source stays pristine in `kernel/`; all fixes are in the
downstream C11 tree under `os/` and `gui/`.

## Method

1. Read the downstream syscall implementations in `os/kernel/sys/` and the
   device interfaces in `os/kernel/reunix/`.
2. Compare each destructive operation with the issue's phases.
3. Fix in the kernel, not in UDE.
4. Verify with host CTest and a guest test binary run in QEMU through a serial
   shell (`-m 1024`, V7 IA-32 image).

## Fixed and verified

| # | Hardening gap | Location | Fix | Evidence |
|---|---|---|---|---|
| 1 | Root could unlink `/`, filesystem roots and top-level system directories | `os/kernel/sys/sys4.c` | `EPERM` for root inode, mounted roots and protected root entries | QEMU: `/etc` `EPERM`, `/` `ENOENT` |
| 2 | `unlink(".")` / `unlink("..")` corrupted the directory tree | `os/kernel/sys/sys4.c` | Explicit `EPERM` | QEMU: both `EPERM` |
| 3 | Even root could unlink a non-empty directory | `os/kernel/sys/sys4.c` | `EEXIST` after scanning the directory | QEMU: `EEXIST` |
| 4 | `/etc/passwd`, `/etc/group`, `/unix`, `/bin/*`, `/dev/*`, `/boot/*` were deletable | `os/kernel/sys/sys4.c`, `os/kernel/sys/main.c` | Inode table resolved at boot; `unlink` refuses them | QEMU: all `EPERM` |
| 5 | `chmod`/`chown` could weaken protected objects | `os/kernel/sys/sys4.c` | `EPERM` for protected inodes | QEMU: `/etc` and `/etc/passwd` `EPERM`, `/tmp` allowed |
| 6 | Hard links could alias protected objects | `os/kernel/sys/sys2.c` | `EPERM` for protected inodes | QEMU: `link("/etc/passwd")` `EPERM` |
| 7 | `kill` could signal `init`, `SSYS` kernel processes, zombies or idle slots | `os/kernel/sys/sys4.c` | `EPERM`, and kernel/init slots skipped | QEMU: PID 1 `EPERM`, zombie `ESRCH` |
| 8 | A process-group `kill(0)` aborted at the first protected member | `os/kernel/sys/sys4.c` | Continue scanning for group signals | Code review; not exercised in QEMU |
| 9 | UMonitor selected a row index that re-sorting could change, so End Proc could signal a different process | `system-monitor/ui/process_view.c`, `system-monitor/core/monitor.c` | Selection stored and re-resolved by PID | Host tests |
| 10 | V7 rename deleted the destination before knowing the move would succeed | `gui/ude/platform_v7.c` | Refuse an existing destination; never copy a directory as a file; remove a partial copy | Build and code review |
| 11 | Free memory undercounted at the first empty `coremap` slot | `os/kernel/reunix/dev_fb.c` | Sum every slot | QEMU: `vmstat` shows real values |
| 12 | Unnamed processes were all labelled `kernel` | `os/kernel/reunix/dev_fb.c` | `swapper`, `init`, `idle`, `ude`, `proc` | QEMU `ps` |
| 13 | Sustained serial output reset the machine (recursive TX interrupts overflowed the kernel stack) | `os/kernel/dev/sr.c` | Drain the output queue synchronously; receive-only UART interrupts | QEMU: `seq 1 300` and `ls /bin` complete |
| 14 | Any user could hard-link another user's file | `os/kernel/sys/sys2.c` | Non-root callers may only link files they own | QEMU: uid 5 linking `/bin/sh` `EPERM`; own file and root allowed |
| 15 | Any user could delete another user's file in a shared directory | `os/kernel/sys/sys4.c` | Sticky-directory semantics: only root, the file owner or the directory owner may unlink in a 1777 directory | QEMU: uid 6 `EPERM` in sticky `/tmp`, owner succeeds, uid 6 succeeds in a non-sticky 777 directory |
| 16 | `mount`/`umount` did not check the caller (relied on device permissions) | `os/kernel/sys/sys3.c` | Require `suser()` in both calls | QEMU: uid 5 gets `EPERM` from both |
| 17 | UDE desktop ran as UID 0 (`root`) | `gui/mw/mw_session.c`, `os/user/v7_syscalls.S` | Open `/dev/fb0`/`/dev/mouse`/`/dev/kbd`, then drop privileges via `v7_setgid(1000)` + `v7_setuid(1000)` to `reunix` | QEMU: `UMonitor` Processes tab & desktop widget show `uid=1000` (`reunix`) |
| 18 | No `/etc/shadow` or salted SHA-256 password verification; no per-user `/home` isolation | `gui/mw/mw_auth.c`, `tools/build-reunix-image.sh` | Salted SHA-256 `$5$<salt>$<hex>` in `/etc/shadow` (`0600`), locked `root` (`!locked`), `/home/reunix` & `/home/guest` (`0700`), per-user `~/.ude.conf` | CTest `mw-auth` (`16/16`+); QEMU reboot persistence of `/home/reunix/.ude.conf` |
| 19 | UMonitor process selection & termination | `system-monitor/core/process.c`, `gui/mw/mw_sysmon.c` | Selection tracked by PID; `umon_process_can_terminate` enforces UID/admin & guards `SSYS`/PID 0/1 | CTest `umonitor-process` (`22/22`); QEMU `Processes` tab |

## Open

| Area | Risk | Status |
|---|---|---|
| Login/session | `mwsession` drops privileges to `reunix` (`uid=1000`) automatically; no interactive graphical login/logout/user-switch greeter yet | Open |
| Supplementary groups | Kernel tracks primary `uid`/`gid` only; no multi-group `setgroups()` list | Open |
| Account CLI parity | Host/V10 `useradd`/`userdel` exist in userland, but interactive V7 `/etc/shadow` rotation tools are not yet wired in the desktop | Open |
| Syscall audit | Only the destructive paths above were reviewed; no complete audit or fuzzing of all V7 calls | Open |
| Kernel memory safety | No sanitizer is possible on this freestanding kernel; V7 segmentation is the isolation boundary | Open |
| Boot integrity | `/unix` and `/boot` are not verified before execution | Open |

## Verification commands

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The guest checks are automated:

```sh
tools/build-reunix-image.sh          # builds the kernel, UDE and the image
tests/kernel/run-qemu-security-tests.sh
```

`tests/kernel/security_guard.c` runs inside ReUnix and checks unlink, chmod,
chown, link, kill and setprio protections. The runner installs it into a copy of
the image, boots QEMU with a serial shell, and fails unless
`SECURITY TESTS PASSED` appears in the log. It needs `clang`, `ld.lld` and
`qemu-system-i386`.

## Honest status

Issue #54 is **partially complete**. Kernel destructive-filesystem/process-signal
protections, the unprivileged `reunix` (`uid=1000`) desktop session, `/etc/shadow`
(`0600`) salted SHA-256 verification, `/home/<user>` (`0700`) isolation, and
per-user `~/.ude.conf` persistence are implemented and verified. Interactive
graphical login/logout/user-switching, supplementary groups, complete syscall
fuzzing, memory-safety tooling, and boot integrity remain open.

## Enforcement audit update (issue #54 security acceptance)

Full identity model, enforcement-point table, QEMU acceptance matrix, and the
remaining-holes list are in `docs/SECURITY_ARCHITECTURE.md`.

Additional kernel defects fixed in the same sweep:

| # | Hardening gap | Location | Fix | Evidence |
|---|---|---|---|---|
| 20 | Non-root `mknod()` skipped `namei()` and could reach `maknode()` with a stale parent inode | `os/kernel/sys/sys2.c` | `suser()` required before lookup/creation | QEMU UID 1050 `mknod` -> `EPERM` |
| 21 | Trailing slash resolved files and allowed creating files through `name/` | `os/kernel/sys/nami.c` | Trailing slash requires a directory (`ENOTDIR`) | QEMU `open("/etc/passwd/")`, `creat(".../")` -> `ENOTDIR` |
| 22 | `..` could climb out of a `chroot()` root | `os/kernel/sys/nami.c` | Clamp `..` at `u_rdir`/`rootdir` | QEMU jailed process `../../etc/passwd` blocked |
| 23 | Non-root could open raw block devices (`/dev/hd*`) and bypass file permissions | `os/kernel/sys/fio.c` | `openi()` requires `suser()` for `IFBLK`/`IFMPB` | QEMU UID 1050 open -> `EPERM` |
| 24 | `/dev/mem` and `/dev/kmem` accessible by non-root when node mode allows | `os/kernel/dev/mem.c` | Driver requires `suser()` for minor != 2 | QEMU UID 1050 read/write -> `EPERM` with nodes chmod 0666 |

Verification:

```sh
tests/security/run-qemu-security-acceptance.sh   # PASS kernel-security-acceptance
tests/kernel/run-qemu-security-tests.sh          # PASS kernel-security-guard
ctest --test-dir build --output-on-failure       # 34/34
tools/verify-provenance.sh                        # OK
```

Still open: no authenticated login or shadow-password verifier, the desktop
session starts as root with a cosmetic plaintext login overlay, historical
setuid helper audit, filesystem TOCTOU races, and kernel memory-safety tooling.
