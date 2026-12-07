# Historical change record

No historical V7 file has been changed in the initial foundation. The first historical import must preserve a pristine upstream snapshot under `vendor/` and record each downstream modification here.

For every changed historical file, record:

- upstream source and revision;
- changed functions;
- exact reason for the change;
- mechanical versus behavioral classification;
- original and new behavior;
- why an adapter was insufficient;
- tests and regression results.

## Import

- Upstream source: TUHS Unix V7 (`v7-src`), mirror revision `c791eee8388f2b1c272ad838f017ef50f3a56e3d`.
- Imported paths: `kernel/` from `usr/sys/`, `userland/` from the V7 public headers and `usr/src/lib*/`, `utils/` from `usr/src/cmd/` minus `sh/` and from `usr/src/games/`, `shell/` from `usr/src/cmd/sh/`.
- Changed functions: none.
- Classification: mechanical (import only, no source edits).
- Original and new behavior: no behavior change; the historical source is preserved byte-for-byte and marked with `NOTICE.md`.

## No changes since import

No historical file has been edited since the verbatim import. Any future change requires an entry here before the file is modified.
