# ReUnix Security Architecture

Issue #54 kernel security workstream — audited and verified on IA-32 ReUnix
(Research Unix V7 lineage). This document records the identity model, the
kernel enforcement points that actually gate access, the QEMU acceptance
matrix, the authentication/startup gaps, and an explicit list of what is
**not** secure yet.

Scope of this audit: UID/GID representation, privilege checks, syscall
argument validation, user-pointer validation, path traversal, symlink
handling, inode ownership, file/directory/device-node permissions, mount
permissions, executable loading, process ownership, signal permissions,
filesystem races, integer overflow, buffer boundaries, kernel/user memory
access, destructive filesystem operations, and privileged startup scripts.

## 1. Threat model

- **Trusted:** the kernel itself, UID 0 (root), the boot media, and physical
  access to the machine. Root can read/write `/dev/mem` and overwrite ordinary
  files such as `/etc/passwd`; that is the historical Unix model.
- **Untrusted:** any process whose effective UID is nonzero. Such a process
  must not be able to escalate to UID 0, read another user's private files,
  modify system binaries/directories, alter file ownership, signal protected
  processes, escape a chroot, or crash the kernel with malformed syscall
  arguments.
- **Not defended:** a compromised kernel, a compromised setuid-root binary,
  or an attacker with direct access to the disk image.

## 2. Identity model

- **Kernel state:** `struct user` holds 16-bit `u_uid`/`u_gid` (effective) and
  `u_ruid`/`u_rgid` (real) in `os/kernel/h/user.h`. `struct proc.p_uid`
  records the effective UID for signal/permission checks.
- **Credential changes:** `setuid(2)`/`setgid(2)` (`os/kernel/sys/sys4.c`)
  accept only the caller's real ID or root. `execve(2)` applies the `ISUID`
  and `ISGID` bits of the executed file and sets `p_uid` to the file owner
  (`os/kernel/sys/sys1.c`). Process tracing suppresses setuid/setgid and
  delivers `SIGTRC`.
- **Limitations inherited from V7:** there is no saved set-UID, no
  supplementary-group list (`setgroups`), and one GID per process. Group
  checks use only `u_gid` against the inode `i_gid`.
- **Accounts on the reference image** (`tools/build-reunix-image.sh`):
  `/etc/passwd` is mode `0644`, `/etc/group` `0644`, `/etc/shadow` `0600`
  root-owned. Static entries are `root` (locked in shadow), `reunix` (UID
  1000), and `guest` (UID 1001); passwords are salted SHA-256 `$5$salt$hex`
  in `/etc/shadow`. `useradd(1)`/`userdel(1)` maintain `/etc/passwd` only and
  write `*` in the password field.
- **Identity boundaries in the filesystem:** `/home/<user>` is created mode
  `0700` owned by that user; the system trees (`/bin`, `/etc`, `/usr`,
  `/lib`, `/unix`, `/boot`, `/kernel`, `/dev`, `/tmp`) are rooted in the boot
  image. `/tmp` is `0777` (no sticky bit in the base image), so V7 sticky
  semantics are enforced by the kernel when a directory has `ISVTX`.

## 3. Kernel enforcement points

Permission checks are in the kernel, not in userland or the desktop UI.

| Area | Enforcement | Location | Status |
|---|---|---|---|
| Path traversal | Search requires `IEXEC` on each directory; create/delete requires `IWRITE` on the parent | `os/kernel/sys/nami.c` | Real |
| Trailing slash | A trailing `/` requires the final inode to be a directory (`ENOTDIR`); creation through a trailing slash is refused | `os/kernel/sys/nami.c:64`, `:133` | Real (fixed this workstream) |
| `chroot` confinement | `..` is clamped at the process root (`u_rdir`, else `rootdir`) so it cannot climb out of a chroot | `os/kernel/sys/nami.c:218` | Real (fixed this workstream) |
| File read/write/exec permissions | Owner/group/other mode bits; root bypass; write checks read-only FS and busy text | `os/kernel/sys/fio.c:155` (`access`) | Real |
| Open/truncate | `open1` checks access before truncation; `EISDIR` for write on directories | `os/kernel/sys/sys2.c` | Real |
| Inode ownership | `owner()` requires owner or root; `chmod` owner/root, `chown` root only; protected system inodes cannot be chmod/chowned/chowned/linked, even by root | `os/kernel/sys/fio.c:195`, `os/kernel/sys/sys4.c:488`, `:514` | Real |
| Hard links | Non-root may link only files it owns; protected inodes refused; directory links require root | `os/kernel/sys/sys2.c:214` | Real |
| Device node creation | `mknod(2)` requires root; a non-root caller previously skipped `namei()` and reached `maknode()` with a stale parent inode | `os/kernel/sys/sys2.c:275` | Real (fixed this workstream) |
| Raw block devices | Opening `IFBLK`/`IFMPB` requires root, independent of device node mode; prevents raw-disk permission bypass and `/etc/shadow` disclosure | `os/kernel/sys/fio.c:131` | Real (fixed this workstream) |
| Physical/kernel memory | `/dev/mem` and `/dev/kmem` require root in the driver, independent of node mode; `/dev/null` remains usable by all | `os/kernel/dev/mem.c:28`, `:47` | Real (fixed this workstream) |
| Protected destructive operations | `unlink` refuses filesystem roots, `.`/`..`, top-level system entries and protected inodes; non-empty directories return `EEXIST` even for root | `os/kernel/sys/sys4.c:373` | Real |
| Sticky directories | With `ISVTX`, only root, the file owner, or the directory owner may unlink an entry | `os/kernel/sys/sys4.c:399` | Real |
| Mount/umount | Both require `suser()` in addition to device permissions | `os/kernel/sys/sys3.c:131`, `:200` | Real |
| Process signals | `kill` allows root or matching UID; PID 0/1, `SSYS` kernel processes, zombies, and idle slots are refused | `os/kernel/sys/sys4.c:556` | Real |
| Priority changes | `setprio` allows root or the process owner (only to raise nice); kernel/init/zombie slots refused | `os/kernel/sys/sys4.c:150` | Real |
| Executable loading | `exec` requires any execute bit and non-empty `IFREG`; ELF32 header/segment bounds are checked; setuid/setgid applied after load | `os/kernel/sys/sys1.c` | Real (validated by tests) |
| User pointers | `copyin`/`copyout`/`fubyte`/`fuword` bound pointers to the 64 MiB user window and recover faults via the `nofault` mechanism | `os/kernel/conf/mch.S` | Real (validated by tests) |
| Syscall argument bounds | bad fds, negative offsets, oversized `poll`/`mmap` requests return errors instead of panicking | `os/kernel/sys/{sys2,sys3,sys4,sys_poll,sys_mmap}.c` | Real (validated by tests) |
| Account database | `/etc/passwd` and `/etc/group` are mode-protected and also kernel-protected inodes (unlink/chmod/chown/link refused) | `os/kernel/sys/sys4.c` (`reunix_protect_init`) | Real |
| Symlinks | **V7 has no symlink ABI** — there is no `symlink(2)`/`readlink(2)` syscall or symlink inode handling in this kernel, so there is no symlink traversal surface. Hard-link aliasing is covered above. | `os/kernel/sys/sysent.c` | N/A by ABI |

### Syscall argument validation details

- `trap.c` reads syscall arguments with `fuword`; an out-of-range pointer
  becomes `-1` and the syscall's own pointer reads/writes set `EFAULT`.
- `copyin`/`copyout` reject addresses outside `[0, 0x4000000)` and lengths
  that wrap the 64 MiB user window.
- `read`/`write` with a negative count or an offset below zero do not crash
  the kernel; `readi` rejects negative offsets (`EINVAL`) and a zero-length
  file read returns 0.
- `sys_poll` caps `nfds` at 32; `sys_mmap` caps page count at 4096 and
  validates `prot`, `fd`, and page-aligned non-negative offsets.
- Failed operations were verified to leave target file content, mode, owner,
  and the account database unchanged.

## 4. Security acceptance test suite

The suite lives in `tests/security/` and runs against a real booted ReUnix
image under QEMU:

- `tests/security/run-qemu-security-acceptance.sh` — host driver. It builds
  the two guest binaries, installs them into a copy of
  `build-x86/reunix-<version>-x86.img`, mounts `/usr`, and drives the real V7
  shell over the serial console.
- `tests/security/sec_acceptance.c` — guest test binary. Creates a non-root
  identity with `/usr/bin/useradd -u 1050 -g 1000 sectest`, then runs the
  privilege checks as UID 1050 and the protected-object checks as root.
- `tests/security/sec_as.c` — drops to a chosen UID/GID and executes a
  program, so the driver can run real shell redirections as a non-root user.

Command:

```sh
tools/build-reunix-image.sh
tests/security/run-qemu-security-acceptance.sh
```

Expected final line: `PASS kernel-security-acceptance`.

### Matrix (verified)

Environment: macOS arm64 host, `qemu-system-i386` 11.2.0, IA-32 image
`build-x86/reunix-0.0.4-x86.img`, QEMU `-M pc -m 1024`, serial shell, one
root-owned baseline and a live UID 1050 account created with `useradd`.

| Requirement | Check | Result |
|---|---|---|
| Non-root cannot overwrite protected binaries | `open("/bin/sh", O_WRONLY)`, `creat("/bin/sh")`, `creat("/bin/sec_evil")`, `/usr/bin/clear`, `/usr/bin/sec_evil` all denied | PASS |
| Non-root cannot modify protected system dirs | `creat("/etc/sec_evil")`, unlink `/etc/motd`, `/etc/passwd`, chmod/chown `/bin/sh`, `/etc`, `/etc/passwd`; setuid `/bin/mkdir /etc/sec_evil_dir` refused by real-UID `access()` | PASS |
| Non-root cannot chown to another user | `chown` own file to 1001, `chown` root file to 1050 -> `EPERM`; UID unchanged | PASS |
| Non-root cannot read another user's private file | `/home/guest_private` (1001, 0700), `/home/root_private` (0700), `/tmp/sec_root_private` (0600), `/etc/shadow` (0600) all `EACCES` | PASS |
| Non-root cannot kill protected processes | `kill(1, SIGTERM)` and kill of a root-owned process denied; init/kernel/zombie protections | PASS |
| Hard-link/symlink traversal | V7 has no symlinks; `link("/bin/sh")`, `link("/etc/passwd")` `EPERM`; own-file link allowed | PASS |
| Path traversal | `..` into private dir remains `EACCES`; traversal through absent component `ENOENT`; dot entries resolve; `unlink(".")`, `unlink("..")` `EPERM`; trailing slash on file `ENOTDIR`, trailing-slash creation refused | PASS |
| chroot confinement | jailed process: root marker readable, `/../etc/passwd`, `../etc/passwd`, `/../../etc/passwd`, `../../etc/passwd`, `/etc/passwd` all `ENOENT` | PASS |
| Raw device / kernel memory | non-root open of `/dev/hd0a`, `/dev/hd0e` -> `EPERM`; with `/dev/mem` and `/dev/kmem` chmod 0666, open succeeds but read/write -> `EPERM` from the kernel | PASS |
| Invalid syscall arguments | bad pointers (`open`/`creat`/`chdir`/`stat`/`write`/`chmod`/`chown`/`link`/`unlink`) -> `EFAULT`; bad/negative fds -> `EBADF`; negative read count, negative offset, bad `mmap`/`poll` args -> proper errors; a child runs and file I/O works afterwards | PASS |
| Failed operations do not corrupt data | original file content `ORIGINAL-DATA`, mode 0644, UID 0 intact; non-empty directory intact; `/etc/passwd` root and `sectest` entries intact, no injected content; `/bin/sh` size intact; `/etc/shadow` intact | PASS |
| Account database protected | root unlink/chmod/chown/link `/etc/passwd` -> `EPERM`; non-root write/truncate/account-modification -> `EACCES`; shell redirection to `/etc/passwd` fails | PASS |
| Privileged syscalls | non-root `mknod` -> `EPERM` and creates nothing; `mount`/`umount` root-only (covered by legacy guard suite) | PASS |
| Kernel stays alive | all of the above run in one QEMU session ending in `SECURITY ACCEPTANCE PASSED`, with no panic/reset | PASS |

### Defects confirmed and fixed in this workstream

Baseline run of `tests/security/run-qemu-security-acceptance.sh` reported 10
FAIL lines (trailing-slash checks, raw block device opens, `/dev/mem` /
`/dev/kmem`, and the account-database check that was blocked by the test
driver using `/bin/useradd` instead of `/usr/bin/useradd`). The kernel
defects fixed with tests are:

| Defect | Baseline evidence | Fix | Test |
|---|---|---|---|
| Non-root `mknod()` skipped `namei()` and could create an inode through stale `u_pdir` | Code path in `os/kernel/sys/sys2.c` (`if(suser())` around only the name lookup) | `suser()` required before any lookup/creation | `uid1050: mknod device node` / `mknod created nothing` |
| Path with trailing slash resolved to a file and created files | `open("/etc/passwd/")` succeeded; `creat("/tmp/sec_newslash/")` created a file | `namei` tracks trailing slash and requires a directory | `trailing slash on file/creation` (root + uid1050) |
| `..` could climb above a `chroot` root | `open("/../../etc/passwd")` escaped to the real `/etc/passwd` | `namei` clamps `..` at `u_rdir` / `rootdir` | `chroot: .../etc/passwd blocked` |
| Non-root could open raw block devices (bypassing all file permissions) | `open("/dev/hd0a")` and `open("/dev/hd0e")` succeeded | `openi` requires `suser()` for `IFBLK`/`IFMPB` | `open raw block device ...` -> `EPERM` |
| `/dev/mem` and `/dev/kmem` were usable by non-root whenever node mode allowed | baseline read of `/dev/mem` worked, `/dev/kmem` reached `ENXIO` without a privilege check | driver requires `suser()` for minor != 2 | `read/write /dev/mem`, `read /dev/kmem` -> `EPERM` |

Additionally retained from earlier #54 work and re-verified by the suite:
protected system inodes, sticky-directory checks, hard-link ownership,
non-root `unlink`/`chmod`/`chown` denials, protected `kill` targets, and
`mount`/`umount` privilege checks.

### Other validation in this run

```sh
cmake -S . -B build && cmake --build build --parallel
ctest --test-dir build --output-on-failure     # 100% tests passed, 34/34
tools/verify-provenance.sh                      # Provenance OK: 1265 historical files
tests/kernel/run-qemu-security-tests.sh         # legacy guard suite (see PR log)
```

## 5. Startup path and authentication

What exists today:

- The kernel builds process 1 from the historical `icode` and it execs
  `/etc/init`. The bootable image reaches a **single-user root shell**; the
  serial/console path used by tests runs `/bin/sh` as UID 0 with no
  authentication. `/.profile` and `/etc/rc` in the image mount `/dev/hd0e` on
  `/usr`, fix `/etc/shadow` to `0600`, create `/home/reunix` and `/home/guest`
  (0700), and start the desktop (`/usr/bin/ude`).
- `/etc/shadow` stores salted SHA-256 `$5$salt$hex` hashes for `reunix` and
  `guest`; `root` is marked `!locked`. `/etc/passwd` contains `x` in the
  password field.
- The historical V7 `/bin/login`, `/bin/su`, and `/bin/passwd` binaries are
  present and setuid-root, but they use the old `/etc/passwd` `crypt(3)`
  scheme, not `/etc/shadow`; they are not wired into the startup path.
- The UDE desktop has a login overlay (`gui/ude/desktop.c`). It loads accounts
  from `/etc/passwd` (`os/user/ude_main.c:load_user_accounts`) and compares
  the password against the **plaintext field after the username**, which is
  `x` in the current image. The overlay does not change the process UID, and
  `/.profile`/`/etc/rc` launch `/usr/bin/ude` as root. It is a UI dialog, not
  authentication or privilege separation.

What is missing (filed as gaps, not built here):

1. **No authentication gate for the shell or desktop session.** Booting lands
   at a root shell; the desktop login can be satisfied with the literal `x`
   and does not drop privileges.
2. **No shadow password verifier.** The salted SHA-256 hashes exist on disk
   but no program in the V7 userland verifies them. `/bin/login` and
   `/bin/passwd` do not understand `/etc/shadow`.
3. **No session privilege drop.** The desktop and its terminal run with UID 0
   today. Privilege separation for the GUI session is not implemented in this
   workstream.
4. **No account lockout/rotation/audit trail**, no login retry throttling, no
   secure-tty ownership enforcement for console/serial, and no per-login
   audit log.
5. **No boot integrity check** for `/unix` and `/boot`.

This workstream deliberately did not build a lock screen; the kernel
enforcement points above are what protect a non-root process after an
identity change, not the graphical dialog.

## 6. What is NOT secure yet

State plainly: **ReUnix is not a multi-user secure operating system today.**

- **No login security:** a person at the console gets a root shell, and the
  desktop login is cosmetic and accepts the `x` field; there is no shadow
  verification, no session UID drop, no audit log, no failed-login throttling.
- **Root is fully trusted:** root can overwrite `/etc/passwd`, read `/dev/mem`,
  and modify any file (though unlink/chmod/chown/link of protected inodes are
  blocked). Compromise of a setuid-root V7 utility is game over.
- **Historical setuid helpers are unaudited:** `/bin/mkdir`, `/bin/rmdir`,
  `/bin/login`, `/bin/su`, `/bin/passwd` are historical setuid-root binaries.
  The test suite confirms `/bin/mkdir` still respects the caller's real UID
  for its `access()` check, but the historical binaries have not received a
  full code audit.
- **No symlink facility, so no symlink hardening:** any future symlink
  implementation must resolve permissions on the target, not the link.
- **V7 filesystem races remain:** `namei`/`unlink`/`link` do not lock the path
  across the whole operation; concurrent renames/removals can create TOCTOU
  races. No rename syscall exists to fix this within the V7 ABI.
- **Name components longer than 14 characters are silently truncated** by
  V7 `namei` instead of returning `ENAMETOOLONG`; path length/collision
  behavior is historical.
- **No supplementary groups, capabilities, saved set-UID, ACLs, mandatory
  access control, or fine-grained device ACLs.**
- **Device surface:** `/dev/fb0`, `/dev/mouse`, `/dev/kbd`, `/dev/pty*`, and
  `/dev/console` remain world-accessible by design for the desktop; the
  `/dev/fb0` process-table and memory ioctls expose kernel-maintained process
  lists to any opener. Raw block devices and `/dev/mem`/`/dev/kmem` are now
  root-only.
- **Kernel memory safety relies on V7 segmentation plus copyin/copyout
  bounds.** There is no sanitizer, no KASAN, no SMAP/SMEP, and no systematic
  syscall fuzzer beyond the acceptance suite. Kernel panics are still possible
  from unvalidated legacy code paths.
- **Resources and denial of service** (disk filling, fork bombs, CPU hogs)
  are not bounded by this workstream.
- **Physical/serial console and disk image are trusted.** Anyone who can boot
  the image or attach the disk has full control.

## 7. Reproduce

```sh
export REUNIX_MATERIALS=/path/to/reunix-materials
cmake -S . -B build && cmake --build build --parallel
ctest --test-dir build --output-on-failure
tools/verify-provenance.sh
tools/build-reunix-image.sh
tests/security/run-qemu-security-acceptance.sh
tests/kernel/run-qemu-security-tests.sh
```

The QEMU scripts require `clang`, `ld.lld`, `qemu-system-i386`, and GNU
`timeout`. The security acceptance runner prints `PASS
kernel-security-acceptance` only when the guest log contains `SECURITY
ACCEPTANCE PASSED`, the non-root account was created via `useradd`, no `FAIL`
lines were emitted, `/etc/passwd` still holds the root and `sectest` entries,
and no shadow hash leaked to the shell.
