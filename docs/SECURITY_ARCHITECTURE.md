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
  root-owned. Static entries are `root` (UID 0, home `/root`), `reunix` (UID
  1000), and `guest` (UID 1001). `/etc/passwd` stores `x` in the password
  field; `/etc/shadow` stores password hashes. The reference image has
  documented default passwords (`root`, `reunix`, `guest`) intended for
  bring-up only; change them with `passwd(1)`. `useradd(1)`/`userdel(1)`
  maintain both `/etc/passwd` and `/etc/shadow`: new accounts are written
  with `x` in `/etc/passwd` and a locked `!locked` shadow entry until root
  sets a password with `passwd(1)`.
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
| Account database | `/etc/passwd`, `/etc/group`, and `/etc/shadow` are mode-protected (0644/0644/0600 root-owned); `/etc/passwd` and `/etc/group` are also kernel-protected inodes (unlink/chmod/chown/link refused); non-root writes to all three fail permission checks. `/etc/shadow` is writable only through root or the setuid-root `passwd(1)`. | `os/kernel/sys/sys4.c` (`reunix_protect_init`), `os/kernel/sys/fio.c` | Real |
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

The account/authentication acceptance suite is documented in section 4a below.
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

## 5. Startup path, authentication and sessions

Implemented by the accounts/authentication workstream (`user/commands/login.c`,
`getty.c`, `passwd.c`, `logout.c`, `os/user/v7_auth.c`):

- **Boot path:** the kernel starts `/etc/init`, which spawns the historical
  single-user shell reading `/.profile`. On ReUnix, `/.profile` mounts
  `/dev/hd0e` on `/usr`, fixes `/etc/shadow` to `0600`, creates `/root`
  (0700), `/home`, `/home/reunix` and `/home/guest` (0700 for users), then
  `exec /etc/getty console`. `getty` runs `/bin/login` in a loop; when a login
  shell exits, `getty` respawns the login prompt. The historical `/bin/login`,
  `/bin/getty` and `/bin/passwd` are replaced in the image by the C11 ReUnix
  implementations.
- **Single-user mode:** create `/etc/single-user` on the root filesystem
  before booting (for example from the image or an administrator shell). When
  present, `getty` prints `ReUnix single-user mode (root shell).` and execs
  `/bin/sh` as root instead of login. Remove the file to return to multi-user
  authentication. The security/auth test scripts override `/.profile` to
  attach the login stack to `/dev/sr0` for scripted serial runs.
- **Password hashing:** `os/user/v7_auth.c` implements SHA-256, HMAC-SHA256
  and PBKDF2-HMAC-SHA256 (RFC 8018) in C11 with a 12-byte salt and 5,000
  iterations. Hashes are stored as `$r1$5000$<salt-hex>$<hash-hex>` in
  `/etc/shadow`. Verification uses a constant-time digest comparison. No
  plaintext password is stored. Host tests pin RFC PBKDF2-HMAC-SHA256 test
  vectors; the host image-builder helper is `build/reunix-pwhash`.
- **`login(1)`:** prompts for user and password (echo disabled through V7
  `TIOCGETP`/`TIOCSETP`), verifies against `/etc/shadow` when `/etc/passwd`
  has `x`, rejects unknown/locked accounts and wrong passwords, allows three
  attempts per invocation, then exits and is respawned by `getty`. On success
  it sets the target GID then UID (failing closed if the identity change does
  not take), `chdir`s to the home directory, sets `HOME`, `PATH`, `USER`,
  `SHELL`, `TERM`, records the session PID in `/tmp/.reunix-session`, prints
  `/etc/motd`, and execs the account shell as a login shell. If the home
  directory is missing it falls back to `/` with a non-login shell invocation.
- **`passwd(1)`:** installed setuid-root (`04755`) so a non-root user can
  update their own shadow hash. A non-root caller may only change their own
  password and must confirm the current password; root may change any
  account. The tool rejects empty passwords and mismatches, generates a salt,
  updates `/etc/shadow`, and re-applies mode `0600`. It never traverses
  environment-controlled paths in the freestanding build.
- **`logout(1)`:** reads the session PID, removes the session file, and
  terminates the interactive shell so `getty` returns to `ReUnix login:`. This
  exists because the historical V7 Bourne shell keeps `exit` at command level
  for interactive shells and this kernel's tty canonical handler drops the
  EOF (`^D`) character; the shell exits more reliably through `logout`.
- **Account files:** `/etc/passwd` is `0644` root-owned; `/etc/shadow` is
  `0600` root-owned and unreadable/unwritable by non-root (verified). The
  kernel still protects `/etc/passwd` and `/etc/group` inodes against
  `unlink`/`chmod`/`chown`/`link`; `/etc/shadow` relies on permission checks
  and root-owned directory protection.
- **Session state:** the session PID file is removed by `logout` and by
  `getty` after every shell exit; no credential or session state is left
  behind.
- **Desktop:** `/.profile` and `/etc/rc` no longer auto-launch `/usr/bin/ude`
  as root. The GUI overlay in `gui/ude` is still a cosmetic login dialog and
  is not an authentication boundary; the OS login is the `getty`/`login`
  console path above. Launching the desktop from an authenticated session is
  left to future work.

Remaining gaps in this area:

1. **No login retry throttling, account lockout, password aging/rotation
   enforcement, or per-login audit log (utmp/wtmp are not updated).**
2. **`passwd(1)` is a setuid-root C11 binary**; it is small and validated,
   but setuid-root userland remains part of the trusted computing base.
3. **No supplementary groups or `setgroups`** (inherited V7 limitation); the
   session uses the account's primary GID only.
4. **Serial/console tty ownership is not enforced**; `/dev/console` and
   `/dev/sr0` device-node permissions are the access control.
5. **No boot integrity check** for `/unix` and `/boot`.
6. **The UDE desktop session does not drop privileges** when launched from a
   root shell; it is not started by the boot path anymore, but it has not
   been converted into a per-user session.

## 6. What is NOT secure yet

State plainly: **ReUnix now has real console authentication and session UID
separation on the C11 `getty`/`login` path, but it is not yet a hardened
multi-user operating system.**

- **Authentication limits:** default bring-up passwords are published in this
  repository; there is no retry throttle, lockout, password aging, utmp/wtmp
  audit trail, or secure attention key. A person who can boot the image or
  attach the disk is still trusted.
- **Desktop separation:** the GUI (`/usr/bin/ude`) still has a cosmetic login
  overlay and runs with the identity of whoever launched it; it is no longer
  auto-launched as root by the boot path, but a per-user desktop session has
  not been implemented.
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
tests/auth/run-qemu-auth-acceptance.sh
tests/kernel/run-qemu-security-tests.sh
```

The QEMU scripts require `clang`, `ld.lld`, `qemu-system-i386`, and GNU
`timeout`. The security acceptance runner prints `PASS
kernel-security-acceptance` only when the guest log contains `SECURITY
ACCEPTANCE PASSED`, the non-root account was created via `useradd`, no `FAIL`
lines were emitted, `/etc/passwd` still holds the root and `sectest` entries,
and no shadow hash leaked to the shell.

### 4a. Authentication and session acceptance matrix

`tests/auth/run-qemu-auth-acceptance.sh` boots the real image through
`getty`/`login` on the serial tty and asserts:

| Requirement | Evidence in serial log | Result |
|---|---|---|
| Login prompt appears | `ReUnix login: ` | PASS |
| Wrong password rejected (3 attempts) | three `Login incorrect` lines, session ends | PASS |
| Non-root login drops identity | `reunix` shell: `uid=1000(reunix) gid=1000(reunix)` | PASS |
| Root login works | `root` shell: `uid=0(root) gid=0(wheel)` | PASS |
| Guest login works | `guest` shell: `uid=1001(guest) gid=1001(guest)` | PASS |
| Account files root-owned/modes | `ls -l`: passwd `-rw-r--r-- 1 root`, shadow `-rw------- 1 root`, login `-rwxr-xr-x 1 root` | PASS |
| Non-root cannot read shadow | `cat /etc/shadow` fails, no `$r1$` hash in log | PASS |
| Non-root cannot write passwd | shell redirection fails, no `HACK:` entry | PASS |
| Password change works | `passwd` updates shadow, old/new login tested | PASS |
| Logout returns to login | `ReUnix login session ended`/new prompts on each logout | PASS |
| Single-user selection | `/etc/single-user` marker -> root shell (manual QEMU check) | PASS |

Host-side `ctest` runs `reunix-auth` (PBKDF2 RFC vectors, hash verify, shadow
lookup/update/lock/remove) and `reunix-accounts` (useradd/userdel update both
databases).
