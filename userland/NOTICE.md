# Original V7 Unix Code

Everything in this directory is original Research Unix V7 userland source code:
the C library, the math and Fortran support libraries, the startup code, the
system-call stubs, and the public headers. It is not ReUnix code and it is not
UDE code.

- V7 source paths: `usr/include/`, `usr/src/libc/`, `usr/src/libm/`,
  `usr/src/libdbm/`, `usr/src/libmp/`, `usr/src/libF77/`, `usr/src/libI77/`,
  `usr/src/libfpsim/`, `usr/src/libplot/`
- Mapping: `include/` holds the V7 public headers, the remaining directories
  keep the V7 library names.
- Imported verbatim: file contents and file names are unchanged.
- Provenance and checksums: `vendor/unix-v7/PROVENANCE.md` and
  `vendor/unix-v7/MANIFEST.sha256`.

The system-call boundary is visible in `libc/sys/`: each file there is the V7
userland stub for one system call.

Do not edit these files. ReUnix changes belong in new files, adapters, or
reviewable patches, and every change to a historical file must be recorded in
`HISTORICAL_CHANGES.md`.
