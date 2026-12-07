# Original V7 source inventory

The original Research Unix V7 source is imported directly into the repository
root so it is easy to read and use. It is marked **Original V7 Unix Code**, not
ReUnix code.

| ReUnix path | Original V7 path | Files | Contents |
| --- | --- | ---: | --- |
| `kernel/` | `usr/sys/` | 107 | kernel core, system calls, drivers, configuration, kernel headers |
| `userland/` | `usr/include/`, `usr/src/lib{c,m,dbm,mp,F77,I77,fpsim,plot}/` | 402 | public headers, C library, math and support libraries, startup code, system-call stubs |
| `utils/` | `usr/src/cmd/` minus `sh/`, plus `usr/src/games/` | 718 | commands, development tools, text processing, games |
| `shell/` | `usr/src/cmd/sh/` | 31 | the Bourne shell |

Total: 1258 imported source files. Each directory also contains one
`NOTICE.md` that marks its contents; those four notices are the only files in
the four directories that are not original V7 code.

## Kernel and machine layer

- `kernel/sys/` — system-call table (`sysent.c`), system-call implementations
  (`sys1.c` through `sys4.c`), trap and system-call entry (`trap.c`), process
  and inode code, pipes, signals, `exec`, and the scheduler.
- `kernel/dev/` — block and character device drivers.
- `kernel/h/` — kernel headers, including `param.h`, `systm.h`, and `user.h`.
- `kernel/conf/` — configuration files and configuration scripts.
- `kernel/40/` — the V7 `40` bootstrap and link kit.

## Userland

- `userland/include/` — V7 public headers such as `stdio.h`, `sys/`, and
  `a.out.h`.
- `userland/libc/` — C runtime, `crt0`, and the `sys/` directory where each
  assembly file is the userland stub for one system call.
- `userland/libm/`, `libdbm/`, `libmp/`, `libF77/`, `libI77/`, `libfpsim/`,
  `libplot/` — the historical support libraries under their original names.

## Commands and shell

- `utils/` — flattened command set. Command directories keep their names, so
  `awk/` is V7 `usr/src/cmd/awk/` and `games/` is V7 `usr/src/games/`.
- `shell/` — the flattened Bourne shell sources, including `main.c`, `xec.c`,
  `expand.c`, and `builtin.c`.

## Pruning rule

Only source code was imported. Compiled objects, old `.a` archives, PDP-11
executables, prebuilt `unix` kernel images, manuals, dictionaries, and spool
data were left out. Some upstream files are archives of C source, such as
`usr/src/libplot/*.c.a`; they are archives rather than plain source and were not
imported.

## Verification

`vendor/unix-v7/PROVENANCE.md` maps every directory to its V7 source path.
`vendor/unix-v7/MANIFEST.sha256` lists the SHA-256 digest of all 1258 imported
files with repository-root-relative paths. Verify the import with:

```sh
shasum -a 256 -c vendor/unix-v7/MANIFEST.sha256
```

The `vendor-v7-sources` C test checks the same manifest at test time.

## Import rule

Fielded source stays unmodified. Keep every imported file byte-identical to
upstream, put ReUnix changes in new files, adapters, or reviewable patches, and
record each change to a historical file in `HISTORICAL_CHANGES.md`.
