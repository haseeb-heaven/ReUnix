# Userland, libc and commands audit

This document records the Agent 7 audit of the ReUnix IA-32 userland: the
historical V7 command set present in the bootable image, the clean-room
V10-inspired commands, the `os/user` C runtime, executable formats, and the
shell behaviour verified in QEMU.

## Historical V7 userland in the image

Provenance: the V7 kernel/userland binaries on partition `a:/bin` and the
Nordier V7/x86 tools on partition `e:/bin` come from the baseline
`v7x86-0.8a-vm/hd0.img` disk image in the local `reunix-materials` kit. The
historical source trees (`kernel/`, `userland/`, `utils/`, `shell/`) remain
verbatim and are not built by the current image scripts.

- `a:/bin` has 148 entries: `1 ac adb ar arcv as at awk basename bc cal
  calendar cat cb cc checkeq chgrp chmod chown clri cmp col comm cp crypt csh
  cu date dc dcheck dd deroff df diff diff3 du dump dumpdir echo ed egrep
  enroll eqn expr false fgrep file find graph grep icheck iostat join kill ld
  learn lex lint ln login look lookbib lorder ls m4 mail make man mesg mkdir mv
  ncheck neqn newgrp nice nm nohup nroff od osh passwd plot pr prep prof ps
  pstat ptx pwd quot random ranlib ratfor refer restor rev rm rmdir sa sed sh
  size sleep sort sp spell spline split strip struct stty su sum sync t300
  t300s t450 tabs tail tar tbl tc tee tek test time tk touch tp tr troff true
  tsort tty uniq units uucp uulog uux vplot vpr wc who write xget xsend yacc
  yes`.
- `e:/bin` in the base image has 10 entries: `buildall cdcat chroot compress
  fatdir fatget fatput ptdisk uncompress zcat`. `chroot` corresponds to
  `utils/chroot.c`; the rest are Nordier V7/x86 utilities not present in the V7
  `utils/` import.
- `/etc` carries `accton cron dmesg fsck getty init mkfs mknod mount umount
  update wall`, so those V7 commands are present even though they are not under
  `/bin`.
- Verified running in the scripted QEMU session: `sh`, `echo`, `cat`, `cp`,
  `mv`, `rm`, `mkdir`, `ls`, `wc`, `sort`, `grep`, `sed`, `tr`, `date`, `ed`,
  `cmp`, `chmod`, `useradd`/`userdel`, `cc` and `make`. `ed` works for editing;
  `vi` is not present.

### V7 source commands absent from the guest

The following names in `utils/` have no binary in `a:/bin`, `e:/bin` or `/etc`:
`atrun bas c cmake cpp diffh f77 factor games in lpr makeall makekey mip pcc
prep.h primes roff standalone`. Several are development-toolchain or
site-specific sources (`f77`, `pcc`, `c`, `cpp`, `cmake`); no toolchain was
built in this audit.

## V10-inspired clean-room commands

Already present and registered before this audit, all authored in C11 under
`user/commands/` and built into `e:/bin` (mounted at `/usr/bin`):

`compress cut cpio dirname expand fmt fold groups head hoc id mk paste printenv
printf ps renice seq strings tail tput unexpand useradd userdel vmstat xargs`
(26 utilities; `compress` lives in `user/commands/compress/`), plus
`userland/v10/libtermlib/termlib.c` and `userland/v10/libcurses/curses.c`.

All 26 were exercised in the QEMU test. `tput` uses `libtermlib` against the
real `/etc/termcap`; `tput cols`, `clear`, and `cup` were verified.

### Duplicates and shadows

- `ps` and `tail` exist in both the historical `a:/bin` and the new `e:/bin`.
  Because the image sets `PATH=/usr/bin:/bin`, the V10 clean-room versions in
  `/usr/bin` shadow the historical V7 binaries.
- The base image had `/usr/bin/compress`, `/usr/bin/uncompress` and
  `/usr/bin/zcat` as hard links to one Nordier binary. Installing the V10
  `compress` replaces that inode, so `compress` now dispatches on `argv[0]`:
  `uncompress` and `zcat` decompress, and `zcat` writes to stdout.

## libc and startup boundary

The freestanding runtime is `os/user/v7_libc.c`, `os/user/v7_syscalls.S` and
`os/user/v7_crt0.S`; headers are in `os/user/include/` and `os/user/compat/`.
The hosted POSIX shim in `os/user/posix_shim.c` is separate and not linked into
the 26 commands.

- **Startup (`v7_crt0.S`)**: reads `argc`, `argv` and `envp` from the IA-32
  Linux-style stack, stores `envp` in `environ`, calls `main`, pushes the return
  value into `v7_exit`. No constructors/destructors, `.init_array`, or
  `atexit` are supported.
- **Syscalls (`v7_syscalls.S`)**: 35 wrappers; numbers match
  `os/kernel/sys/sysent.c` (exit 1, fork 2, read 3, write 4, open 5, close 6,
  wait 7, creat 8, link 9, unlink 10, chdir 12, time 13, mknod 14, chmod 15,
  chown 16, brk 17, stat 18, lseek 19, getpid 20, mount 21, umount 22, setuid
  23, getuid 24, fstat 28, kill 37, dup 41, pipe 42, poll 45, setgid 46,
  getgid 47, mmap 49, munmap 50, ioctl 54, mprotect 57, socketcall 58, exece 59,
  chroot 61, setprio 62, futex 63). No wrappers exist for `access`, `alarm`,
  `pause`, `umask`, `nice`, `stime`, `sync`, `utime`, `times`, `profil`, `sig`
  or `ptrace`.
- **errno**: `cerror` stores the positive kernel error in `v7_errno` and returns
  `-1`. The kernel sets the carry flag and returns the errno in `%eax`
  (`os/kernel/sys/trap.c`). `v7_errno` was verified as `ENOENT` for a missing
  file in the guest test. `compat/errno.h` declares `errno`, but the
  freestanding runtime has no `errno` symbol; only the hosted shim supplies it.
- **Memory**: `malloc`/`calloc`/`realloc`/`free` use a first-fit free list over
  `v7_brk`/`v7_sbrk`; allocation, reallocation, zeroing and freeing were tested
  in the guest.
- **Stdio**: `printf`/`fprintf` format via `vsnprintf` (supports `%s %c %d %i
  %u %o %x %X %p`, width, `0`/`-` flags, `l`/`ll`/`z`). `stdin`/`stdout`/`stderr`
  are unbuffered wrappers over the raw descriptors; `fopen` supports only `"r"`
  and `"w"` and no append/update modes; `fflush` is a no-op. `sprintf`, `sscanf`,
  `vsprintf`, `rename`, `strdup`, `strtol`, `strtoul` and `abs` are declared in
  headers but not implemented in `v7_libc.c`.
- **String/ctype**: `strlen`, `strcmp`, `strncmp`, `strcpy`, `strncpy`, `strcat`,
  `strncat`, `strchr`, `strrchr`, `strstr`, `memcpy`, `memmove`, `memset`,
  `memcmp`, `atoi`, `qsort`, and the ASCII `ctype` predicates are present and
  were tested in the guest.

## Executable formats

- **a.out 0407**: `tools/build-v7-userland.sh` links each command as ELF32 and
  converts it with `build/elf2aout --magic 0407`. `build-x86/cut` begins with
  `07 01 00 00` (0407 magic) and executes in the guest.
- **ELF32 ET_EXEC**: the kernel loader in `os/kernel/sys/sys1.c` also accepts
  native IA-32 ELF32 (and `PT_INTERP`). `/usr/bin/elfhello` starts with
  `7f 45 4c 46` and prints `REUNIX_ELF32_EXEC_OK` in QEMU.
- The guest `cc` built and ran a small V7 C program successfully; `make` ran a
  trivial makefile. `as` and `ld` are present under `/bin`.

## Shell behaviour verified in QEMU

Scripted checks in `tests/userland/guest-userland-tests.sh` cover:

- pipelines (`a | b`);
- `>`, `>>` and `<` redirection;
- single and double quoting, `$PATH` and `$HOME` expansion;
- backquote command substitution and assignment (`x=\`echo hello\``);
- `$?` exit status after `false`, and after `/bin/sh -c 'exit 13'`
  (returned 13);
- pathname globbing (`/bin/c*`);
- running a compiled program and editing a file with `ed`;
- `/bin/sh -c 'echo ...; exit 9'`.

The historical V7 shell was not modified. Its observed limits are those of the
original: backticks only (no `$(...)`), no shell functions, and lines beginning
with `#` are not treated as comments by this baseline shell.

## Tests

- `tests/userland/run-qemu-userland-test.sh` builds a guest `libc_test` from
  `tests/userland/test_libc.c`, injects it and
  `tests/userland/guest-userland-tests.sh` into a copy of the image, and boots
  QEMU headlessly.
- `tests/run-tests.sh qemu` now runs `tests/userland/run-qemu-*.sh` under the
  `userland-*` status prefix.
- QEMU result: `PASS userland-qemu` (shell, 26 commands, account tools, libc,
  both executable formats, cc/make).
- Host CTest: 37/37 pass after the changes.

## Defects fixed in this audit

- `userland/v10/libtermlib/termlib.c`: `tputs` emitted V7 termcap leading
  padding digits (`50` before `clear`, `5` before `cup`). It now strips the
  leading decimal padding count; `tput clear`/`cup` output matches termcap.
- `os/user/v7_libc.c`: `vsnprintf` lacked `%o`; octal conversion added.
- `user/commands/printf.c`: embedded NUL bytes from octal escapes terminated the
  format early; format length is now tracked.
- `user/commands/groups.c`: the freestanding branch referenced nonexistent
  `v7_geteuid`/`v7_getegid`; it now uses `v7_getuid`/`v7_getgid`.
- `user/commands/compress/compress.c`: dispatches on `argv[0]` so the image's
  `uncompress` and `zcat` hard links decompress.

## Limitations

- The V10 `compress` command writes to stdout; it does not create/remove `.Z`
  files on disk. `-c` is accepted (output is always stdout).
- `ps`, `vmstat` depend on the `/dev/fb0` kernel statistics interface; both run
  in the guest.
- `useradd`/`userdel` were tested against a temporary `REUNIX_ETC` directory,
  not against the live `/etc/shadow`.
- `vi` is not installed in the image; `ed` is available and verified.

## Accounts and sessions

### Files and formats

- `/etc/passwd` (root-owned, mode `0644`) uses the V7 seven-field format:
  `name:password:uid:gid:gecos:home:shell`. ReUnix writes `x` in the password
  field and stores the verifier in `/etc/shadow`.
- `/etc/shadow` (root-owned, mode `0600`) uses
  `name:hash:lastchg:min:max:warn:inactive:expire`. Password hashes are
  PBKDF2-HMAC-SHA256 (`$r1$5000$<salt-hex>$<hash-hex>`, 12-byte salt, 5,000
  iterations). Empty, `!`, or `*` entries are locked and reject login.
- `/etc/group` (root-owned, mode `0644`) keeps V7 group membership syntax.
  Sessions use the account's primary GID from `/etc/passwd`; V7 has no
  supplementary group list for processes.

### Tools

| Command | Purpose |
|---|---|
| `getty` (`/etc/getty`, `/bin/getty`) | Respawns `login` on the console; creates a root shell when `/etc/single-user` exists. |
| `login` (`/bin/login`) | Prompts for credentials, verifies the shadow hash, sets GID/UID, changes to the home directory, sets `HOME`/`PATH`/`USER`/`SHELL`/`TERM`, and execs the account shell. Allows three attempts per prompt. |
| `passwd` (`/bin/passwd`, setuid root) | Changes the caller's own password after verifying the current one; root can change any account (`passwd name`). Rejects empty passwords and mismatches, writes `/etc/shadow` with mode `0600`. |
| `logout` (`/bin/logout`) | Terminates the current login shell so `getty` returns to `ReUnix login:`. Use this instead of `exit` in the interactive V7 shell, whose `exit` returns to command level and whose tty canonical handler drops `^D`. |
| `useradd` / `userdel` | Create/remove `/etc/passwd` entries and synchronized `/etc/shadow` entries. New accounts are locked (`!locked`) until root sets a password with `passwd name`. Home directories are created under `/home/<name>` (0700, owned by the new UID when run as root). |
| `id`, `groups` | Report the session's UID/GID and account names. |

### Startup and single-user mode

The historical `/etc/init` starts a single-user shell that reads `/.profile`.
The ReUnix image's `/.profile` mounts `/usr`, fixes shadow permissions, creates
`/root` (0700) and the user home directories, then `exec`s `/etc/getty console`.
That gives a `ReUnix login:` prompt on the console. When a login shell exits,
`getty` respawns `login`.

To boot into a root single-user shell instead, create the marker file
`/etc/single-user` on the root filesystem before booting (for example with
`v7fs_tool put <image> a <file> /etc/single-user 0644`, or `touch
/etc/single-user` as root and reboot). `getty` prints `ReUnix single-user mode
(root shell).` and executes `/bin/sh` as UID 0. Remove the marker to return to
authenticated multi-user boot.

The reference image contains bring-up default passwords for `root`, `reunix`,
and `guest`; change them with `passwd` before use on any shared or exposed
system.

### Verification

- Host tests: `ctest --test-dir build --output-on-failure` runs `reunix-auth`
  (PBKDF2-HMAC-SHA256 vectors, hash verification, shadow lookup/update) and
  `reunix-accounts` (`useradd`/`userdel` update both databases).
- QEMU test: `tests/auth/run-qemu-auth-acceptance.sh` boots the image through
  `getty`/`login` on the serial console and checks wrong-password rejection,
  `reunix`/`root`/`guest` logins with correct UID/GID, account-file ownership
  and protection, password change and re-login, logout returning to login, and
  the single-user marker path.

### Limitations

PBKDF2 with 5,000 iterations is a reviewable, portable baseline for this
IA-32 V7 platform, not a modern password-hardening target; there is no retry
throttling, account lockout, password aging enforcement, utmp/wtmp audit
trail, or supplementary group support. The setuid-root `passwd` binary and
physical access to the console/disk remain part of the trusted base.
