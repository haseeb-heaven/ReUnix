# Original V7 Unix Code

Everything in this directory is original Research Unix V7 kernel source code.
It is not ReUnix code and it is not UDE code.

- V7 source path: `usr/sys/`
- Contents: kernel core, system calls, device drivers, configuration, machine
  and kernel headers.
- Imported verbatim: file contents and file names are unchanged.
- Provenance and checksums: `vendor/unix-v7/PROVENANCE.md` and
  `vendor/unix-v7/MANIFEST.sha256`.

Do not edit these files. ReUnix changes belong in new files, adapters, or
reviewable patches, and every change to a historical file must be recorded in
`HISTORICAL_CHANGES.md`.

The kernel entry points for system calls are in `sys/sysent.c`, the system call
implementations are in `sys/sys1.c` through `sys/sys4.c`, and the trap and
system-call entry path is `sys/trap.c`.
