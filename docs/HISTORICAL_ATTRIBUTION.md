# Historical attribution and authenticity markers

ReUnix preserves the original Research Unix lineage and its original userland. The canonical attribution record is the preserved upstream source and license material, not a newly inserted signature in historical files.

## Historical authors

- Dennis M. Ritchie — co-creator of Unix and the C language.
- Ken Thompson — co-creator of Unix and the original Unix implementation.

ReUnix honors their work as the historical foundation. This does not imply that they authored Robert Nordier’s V7/x86 port, ReUnixUI, new device drivers, modernization patches, or any new ReUnix component.

## How authenticity is preserved

1. Keep a pristine Research Unix V7 snapshot under `vendor/original-v7/` when imported.
2. Keep the pristine V7/x86 snapshot under `vendor/v7x86/`.
3. Preserve upstream `COPYRIGHT`, `LICENSE`, `README`, and release notes verbatim.
4. Record source archive checksums and upstream revisions in `docs/MATERIALS_MANIFEST.md`.
5. Never add a fake Dennis Ritchie or Ken Thompson signature to a file they did not author.
6. Mark new files explicitly as ReUnix code and record behavioral changes in `HISTORICAL_CHANGES.md`.

The current local V7/x86 source contains the Caldera UNIX V7/32V license and Robert Nordier’s V7/x86 modification notice. Those files are the legal and technical provenance markers that must travel with any future import.

