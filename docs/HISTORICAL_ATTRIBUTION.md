# Historical attribution and authenticity markers

ReUnix preserves the original Research Unix lineage and its original userland. The canonical attribution record is the preserved upstream source and license material, not a newly inserted signature in historical files.

## Lineage policy

ReUnix's Unix lineage is exclusively Bell Labs / AT&T Unix:

- **Research Unix** from Bell Labs (Unix V7 is the preserved foundation; selected V10 userland material is the modernization source).
- **Unix System III, System IV and System V** material only where its provenance is recorded and reviewed.

No code from another Unix-like operating system (Linux, BSD, macOS/XNU, Solaris, AIX, Plan 9, or similar) is imported into the ReUnix kernel, userland, shell or desktop. Host-side developer tooling and tests may run on the developer's operating system, but that tooling is not part of ReUnix and is not shipped in the image.

Third-party non-OS libraries used by UDE (currently Nuklear) are GUI-only and are recorded with their upstream licenses in `THIRD_PARTY.md` and `vendor/third_party/`.

## Historical authors

- Dennis M. Ritchie — co-creator of Unix and the C language.
- Ken Thompson — co-creator of Unix and the original Unix implementation.
- Robert Nordier — author of the V7/x86 IA-32 port (`v7x86-0.8a`).

ReUnix honors Dennis M. Ritchie and Ken Thompson as the creators of Research Unix V7. This does not imply that they authored Robert Nordier’s V7/x86 port, UDE, new device drivers, C11 modernization patches, or any new ReUnix component.

## Actual provenance and source layout

1. **Pristine historical source trees** (never edited in place; each carries a `NOTICE.md`):
   - `kernel/` — V7/x86 kernel source (`usr/sys/`).
   - `userland/` — V7 public headers, C library, support libraries, startup code, and syscall stubs.
   - `utils/` — V7 commands, tools, and games.
   - `shell/` — V7 Bourne shell.
2. **Separated SHA-256 provenance records**:
   - `vendor/unix-v7/PROVENANCE.md`, `vendor/unix-v7/MANIFEST.sha256` (all 1,271 historical files), and `vendor/unix-v7/TUHS_V7_ONLY.sha256` (377 files byte-identical to unmodified TUHS Research Unix V7).
   - `vendor/v7x86/PROVENANCE.md`, `vendor/v7x86/MANIFEST.sha256` (894 files added or modified by Robert Nordier's V7/x86 0.8a port), and `vendor/v7x86/FILE_ORIGIN.tsv` (per-file `tuhs-v7` / `v7x86-modified` / `v7x86-new` mapping).
3. **Downstream ReUnix code** (clearly separated from historical trees):
   - `os/kernel/`, `os/user/`, `gui/ude/`, `include/reunix/`, `src/` — C11 modernization, IA-32 drivers, UDE desktop, and host tools, marked with ReUnix headers.
4. Preserve upstream `COPYRIGHT`, `LICENSE`, `README`, and release notes verbatim, and record source archive checksums in `docs/MATERIALS_MANIFEST.md` and `THIRD_PARTY.md`.
5. Verify provenance and historical checksums with `tools/verify-provenance.sh` (also enforced in `tests/vendor/test_v7_sources.c`).
6. Never add a fake Dennis Ritchie or Ken Thompson signature to a file they did not author.
7. Record every downstream behavioral or C11 modernization change in `HISTORICAL_CHANGES.md`.

The historical V7/x86 source carries the Caldera UNIX V7/32V license and Robert Nordier’s V7/x86 modification notices. ReUnix's MIT license applies only to new ReUnix-authored files and does not relicense historical or third-party code. Those files and the separated manifests in `vendor/unix-v7/` and `vendor/v7x86/` are the canonical legal and technical provenance markers for the repository.
