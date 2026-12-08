# Original V7 Unix Code provenance

This directory records where the original Research Unix V7 source in this
repository came from and how to prove it has not been modified. It contains no
source code of its own.

## Origin

- Upstream source: Diomidis Spinellis' `unix-history-repo`
  (https://github.com/dspinellis/unix-history-repo), branch
  `Research-V7-Snapshot-Development`, and TUHS V7 reference mirror
  (`original-v7-v7-src-c791eee.tar`, commit
  `c791eee8388f2b1c272ad838f017ef50f3a56e3d`).
- Acquisition date: `2026-12-08` (tracked archive checksums in
  `docs/MATERIALS_MANIFEST.md`).
- Upstream archive SHA-256:
  `89491b6858a23621dbc6e86fa5c3d2f6a19a73595faed4d435347805b2b31dad`
  (`reunix-materials/upstream/original-v7-v7-src-c791eee.tar`).
- License: Caldera UNIX V7/32V license (`COPYRIGHT` preserved verbatim). The
  repository MIT license applies only to ReUnix-authored files (`os/`, `gui/`,
  `include/`, `src/`, `tests/`) and does not relicense Research Unix V7.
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

## Updating a vendor snapshot safely

To update a vendor snapshot without overwriting downstream ReUnix code:

1. Work on a dedicated branch (`git checkout -b chore/vendor-update`).
2. Verify upstream archive SHA-256 checksums and licenses before extracting
   into the ignored `reunix-materials/` workspace.
3. Update only the pristine historical trees (`kernel/`, `userland/`, `utils/`,
   `shell/`) — never overwrite `os/`, `gui/`, `include/`, `src/`, or `tests/`.
4. Regenerate `vendor/unix-v7/TUHS_V7_ONLY.sha256`,
   `vendor/v7x86/MANIFEST.sha256`, `vendor/v7x86/FILE_ORIGIN.tsv`, and
   `vendor/unix-v7/MANIFEST.sha256`.
5. Record any behavioral or downstream adaptation deltas in
   `HISTORICAL_CHANGES.md` and `docs/MATERIALS_MANIFEST.md`.
6. Run `./tools/verify-provenance.sh` and `ctest --test-dir build --output-on-failure`.
