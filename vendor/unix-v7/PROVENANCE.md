# Original V7 Unix Code provenance

This directory records where the original Research Unix V7 source in this
repository came from and how to prove it has not been modified. It contains no
source code of its own.

## Origin

- Upstream source: Diomidis Spinellis' `unix-history-repo`
  (https://github.com/dspinellis/unix-history-repo), branch
  `Research-V7-Snapshot-Development` (Research Unix V7 snapshot/development
  history reconstructed from Bell Labs / AT&T UNIX material preserved by The
  Unix Heritage Society).
- Local mirror used for this import:
  `reunix-materials/upstream/unix-history-repo-v7/` (ignored, not committed).
- The V7 base commit in that history is attributed to Bell Labs authors
  (e.g. Ken Thompson, Dennis Ritchie) with 1970s dates; see that repository's
  history for per-file attribution.

## What was imported

Only source code. Compiled artifacts, object files, archives, and data files
were deliberately left out.

| ReUnix path | Original V7 path | Scope |
| --- | --- | --- |
| `kernel/` | `usr/sys/` | kernel core, system calls, drivers, configuration, headers |
| `userland/` | `usr/include/`, `usr/src/libc/`, `usr/src/libm/`, `usr/src/libdbm/`, `usr/src/libmp/`, `usr/src/libF77/`, `usr/src/libI77/`, `usr/src/libfpsim/`, `usr/src/libplot/` | C library, support libraries, startup code, system-call stubs, public headers |
| `utils/` | `usr/src/cmd/` (excluding `sh/`), `usr/src/games/` | commands, tools, games |
| `shell/` | `usr/src/cmd/sh/` | the Bourne shell |

Not imported: `bin/`, `lib/`, `etc/`, `dev/`, `usr/lib/`, `usr/man/`,
`usr/dict/`, `usr/doc/`, `usr/pub/`, `usr/spool/`, `usr/mdec/`, prebuilt `unix`
kernel images, and every `.o`, `.a`, and PDP-11 executable.

## Verbatim rule

Every imported file is byte-for-byte identical to the upstream snapshot. The
only files in the four source directories that are not original V7 code are the
`NOTICE.md` files, which exist to mark the directory contents.

Verify the whole import with:

```sh
cd "$(git rev-parse --show-toplevel)"
shasum -a 256 -c vendor/unix-v7/MANIFEST.sha256
```

`MANIFEST.sha256` lists every imported file with its path relative to the
repository root.

## Changing historical code

Do not edit an imported file in place. Add an adapter, a new file, or a
reviewable patch, and record the change in `HISTORICAL_CHANGES.md`.

## Runtime artifacts kept out of the repository

The ignored `reunix-materials/` directory still holds the upstream mirror,
the V7/x86 port, and the boot images used for emulator testing.

## V7/x86 port separation & manifests

After the TUHS V7 base import, files from Robert Nordier's V7/x86 port
(`reunix-materials/extracted/v7x86-source/source-tree/`, v7x86-0.8a) were
overlaid for the IA-32 target, and PDP-11-only kernel files not present in
V7/x86 were omitted.

To keep TUHS Research Unix V7 and Robert Nordier's V7/x86 provenance strictly
separated, the 1,271 historical files in `MANIFEST.sha256` are partitioned into
two disjoint manifests (`377 + 894 = 1,271`):

- `vendor/unix-v7/TUHS_V7_ONLY.sha256` — 377 files byte-for-byte identical to
  unmodified TUHS Research Unix V7.
- `vendor/v7x86/MANIFEST.sha256` — 894 files added (70) or modified (824) by
  Robert Nordier's V7/x86 0.8a port, with per-file origin tags in
  `vendor/v7x86/FILE_ORIGIN.tsv`.

See `vendor/v7x86/PROVENANCE.md`, `THIRD_PARTY.md`, and `docs/SOURCE_LAYERS.md`
for the V7/x86 port provenance and licensing.
