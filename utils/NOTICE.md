# Original V7 Unix Code

Everything in this directory is original Research Unix V7 command and utility
source code: `cat`, `ls`, `cp`, `mv`, `rm`, `ed`, `sed`, `awk`, `grep`, `find`,
`make`, `as`, `c`, `troff`, the games, and the rest of the V7 command set. It is
not ReUnix code and it is not UDE code.

- V7 source paths: `usr/src/cmd/` (excluding `sh/`) and `usr/src/games/`
- Mapping: command directories are flattened here, so `awk/` is V7
  `usr/src/cmd/awk/` and `games/` is V7 `usr/src/games/`.
- Imported verbatim: file contents and file names are unchanged.
- Provenance and checksums: `vendor/unix-v7/PROVENANCE.md` and
  `vendor/unix-v7/MANIFEST.sha256`.

Compiled V7 binaries and object files were not imported. This tree is source
only.

Do not edit these files. ReUnix changes belong in new files, adapters, or
reviewable patches, and every change to a historical file must be recorded in
`HISTORICAL_CHANGES.md`.
