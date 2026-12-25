# ReUnix V7 userland

ReUnix ships the historical Research Unix V7 userland from the base V7/x86
image (`/bin`, `/usr/bin`) plus ReUnix C11 utilities built from `os/user/` and
`user/commands/`. This document records the ReUnix additions that are not part
of original V7; the security architecture is covered in
`docs/SECURITY_ARCHITECTURE.md`.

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
