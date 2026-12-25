# AT&T / Bell Labs Authenticity Audit

Assessment date: 2026-12-25/26. Repository: `haseeb-heaven/reunix`, branch
`develop` at commit `0cba1c3ca8bab76a345c75415a0af1f6f6ffd78d`.

This audit separates the **historical AT&T / Bell Labs source base**, the
**IA-32 port lineage**, the **ReUnix-authored modernization layer**, and
**added modern components**. It measures source provenance; it does not
measure POSIX or UNIX certification status, which are covered in
`POSIX_CONFORMANCE_MATRIX.md`, `SUS_CONFORMANCE_MATRIX.md` and
`TRUE_UNIX_CONFORMANCE_SCORECARD.md`.

## 1. Method and raw measurements

Commands used (all from the repository root):

```sh
shasum -a 256 -c vendor/unix-v7/MANIFEST.sha256
shasum -a 256 -c vendor/unix-v7/TUHS_V7_ONLY.sha256
awk -F '\t' '{print $2}' vendor/v7x86/FILE_ORIGIN.tsv | sort | uniq -c
find kernel userland utils shell -type f ! -name NOTICE.md -print0 | xargs -0 cat | wc -l
```

Observed results:

- `vendor/unix-v7/MANIFEST.sha256`: **1,265 files checked, 1,265 OK, 0 failures**.
- `vendor/unix-v7/TUHS_V7_ONLY.sha256`: **377 files** byte-identical to the
  unmodified TUHS Research Unix V7 snapshot (`c791eee...`); all 377 verified OK.
- `vendor/v7x86/FILE_ORIGIN.tsv`: 1,271 entries — **377 `tuhs-v7`**,
  **824 `v7x86-modified`**, **70 `v7x86-new`**. The six entries not covered by
  the combined checksum manifest are `userland/libplot/{plot,t300,t300s,t4014,t450,vt0}.c.a`.
- Historical source tree (V7 lineage): **1,269 source files** plus 4
  `NOTICE.md` files, **201,938 lines** excluding the notice files.
- Per-directory inventory (includes `NOTICE.md`):
  | Directory | Files | Lines |
  | --- | ---: | ---: |
  | `kernel/` | 81 | 15,306 |
  | `userland/` | 416 | 17,922 |
  | `utils/` | 744 | 164,539 |
  | `shell/` | 32 | 4,246 |
- Header-marker scan of C/assembly files (excluding `build/` and `vendor/`):
  387 files (71,469 lines) carry the `ReUnix project code` marker; historical
  files carry the original V7 copyright header (and Nordier modification
  notices for the V7/x86 files).

## 2. Research Unix V7 kernel (pristine historical tree)

- **Location:** `kernel/` (from V7 `usr/sys/`).
- **Original release:** Bell Labs Research Unix V7 (1979) via the V7/x86 0.8a
  IA-32 port source tree; upstream provenance is recorded in
  `vendor/unix-v7/PROVENANCE.md` and `vendor/v7x86/PROVENANCE.md`.
- **Original source location:** TUHS `usr/sys/` and Robert Nordier's
  `v7x86-0.8a` (`v7x86-modified` / `v7x86-new` files).
- **Classification:** preserved historical source. Files are unchanged on disk
  relative to the recorded historical baseline; `kernel/NOTICE.md` marks the
  directory "Original V7 Unix Code".
- **Retention:** the whole imported tree is present (100% of the checksummed
  historical baseline). Kernel files: 80 source files, 15,306 lines including
  the notice. 377 TUHS files are byte-identical to unmodified V7; the
  remaining 894 files are Robert Nordier's IA-32 port (modifications and new
  machine-dependent files), whose individual origin is recorded in
  `vendor/v7x86/FILE_ORIGIN.tsv`.
- **Modernization changes:** `HISTORICAL_CHANGES.md` documents the C11
  modernization of a copy in `os/kernel/` (K&R prototypes to C11, varargs
  format, serial console mirror, ELF32 loader hook, mmap/mprotect, AF_UNIX
  sockets, poll, PTYs, futex, sticky-link protection, etc.). The pristine
  `kernel/` tree is not edited in place.

## 3. Research Unix V7 userland (pristine historical tree)

- **Location:** `userland/`, `utils/`, `shell/`.
- **Original source locations:** `usr/include/`, `usr/src/libc/`,
  `usr/src/libm/`, `usr/src/libdbm/`, `usr/src/libmp/`, `usr/src/libF77/`,
  `usr/src/libI77/`, `usr/src/libfpsim/`, `usr/src/libplot/` → `userland/`;
  `usr/src/cmd/` (minus `sh/`) and `usr/src/games/` → `utils/`;
  `usr/src/cmd/sh/` → `shell/`.
- **Classification:** preserved historical source, byte-identical to the
  imported baseline (manifest verified). The C library, public headers, system
  call stubs, commands, development tools (cc, as, ld, make, yacc, lex),
  Bourne shell, and games are original V7 sources.
- **Runtime verification in the guest:** the bootable ReUnix V7 image carries
  original V7 binaries in `/bin`; functional probes in
  `docs/evidence/posix-conformance/journal.log` show:
  `historical.v7_sh`, `.v7_ed`, `.v7_sort`, `.v7_grep`, `.v7_sed`, `.v7_awk`,
  `.v7_cc`, `.v7_make`, `.v7_ar`, `.v7_csh` — all **PASS** (10/10) in the
  actual QEMU guest.
- **Retention:** 1,189 source files across `userland/`, `utils/`, `shell/`
  (415 + 743 + 31), 186,707 lines including notices. All are present in full;
  `utils/` includes the complete V7 command set.

## 4. V7/x86 IA-32 port (historical, separate authorship)

- **Location:** the modified/new historical files under `kernel/`,
  `userland/`, `utils/`, `shell/`, catalogued in `vendor/v7x86/`.
- **Original release:** Robert Nordier's V7/x86 0.8a (1999–2007), a port of
  Research Unix V7 to IA-32.
- **Classification:** historical, not Bell Labs — 824 modified V7 files and 70
  new machine-dependent files (boot loader, assembly, device/console support).
  Attribution is kept separate from the original Bell Labs authorship in
  `vendor/v7x86/PROVENANCE.md` and `docs/HISTORICAL_ATTRIBUTION.md`.

## 5. ReUnix-authored modernization layer (not historical)

- **Locations and measured size:**
  | Component | Files | Lines |
  | --- | ---: | ---: |
  | `os/kernel/` (C11-modernized V7/x86 kernel copy) | 85 | 19,180 |
  | `os/user/` (ReUnix C11 userland runtime, POSIX shim, libc, pthread subset, drivers) | 129 | 19,355 |
  | `gui/` (UDE native C11 desktop) | 67 | 21,744 |
  | `system-monitor/` | 34 | 3,081 |
  | `src/` (host tools) | 8 | 2,507 |
  | `include/` | 8 | 746 |
  | `user/` (V10/SysV-inspired command reimplementations/ports) | 32 | 5,111 |
  | `tests/` | 192 | 19,706 |
  | `tools/` | 67 | 7,717 |
- These files use the `ReUnix project code` header and are modern additions;
  they are **not** original AT&T / Bell Labs source. Icons, build tooling and
  tests are likewise new.
- No Linux, BSD, illumos or other non-AT&T Unix kernel code is imported into
  the V7 kernel path. The C11 kernel copy descends from the V7/V7x86 source;
  each change is recorded in `HISTORICAL_CHANGES.md`.

## 6. Added modern components (evaluated separately, not authenticity losses)

- **UDE** is a new C11 desktop (ReUnix project code). Third-party GUI-only
  libraries (e.g. Nuklear) are recorded in `THIRD_PARTY.md`; they are not part
  of the Unix lineage forecast.
- **MATE** is not built: `docs/C_DESKTOP_EVALUATION.md` records the MATE/GTK 2
  attempt as blocked on the UnixWare 1.0 SVR4.2 base (needs GTK ≥ 2.18,
  GLib ≥ 2.19, X11R6, iconv, pthreads).
- **System V track** (separate branch): real third-party KDE 1.1.2 and Xfce
  3.8.18 run on a genuine AT&T System V Release 4.2-derived UnixWare 1.0
  image; these are modern/third-party desktop components, not part of the Unix
  kernel lineage. Evidence: `docs/SYSV_KDE_TRACK.md`,
  `docs/C_DESKTOP_EVALUATION.md`.

## 7. System V source track

- **Location:** `vendor/sysv/usl-svr42` is a git submodule pinned to
  `fe51183e3855ff974c1d0ecd38b8e9e00896ca36`, a fork of the USL System V
  Release 4.2 source tree (18,621 files, ~190 MB, not copied into ReUnix
  history).
- **Classification:** genuine AT&T / USL System V Release 4.2 source lineage
  (12,482 files with `UNPUBLISHED PROPRIETARY`, 12,523 with UNIX System
  Laboratories copyright text, 12,679 with AT&T copyright text — recorded in
  `docs/SYSV_SOURCE_MANIFEST.md`).
- **Caveat:** the tree has no project-wide open-source license and unresolved
  rights. It is a research/historical integration base only. Runtime images
  (UnixWare 1.0, a SVR4.2-derived Univel product) remain outside the
  repository (`~/.capy/work/sysv/`) and must not be redistributed without
  resolving rights. `docs/SYSV_SOURCE_MANIFEST.md` states this explicitly.

## 8. Authenticity scores (independent of standards conformance)

These are provenance measurements, not a single "percent Unix" claim.

| Dimension | Evidence-backed result |
| --- | --- |
| V7 kernel provenance | Original V7/V7x86 source tree present in `kernel/`; checksums verified; C11 copy in `os/kernel/` with recorded changes |
| V7 userland provenance | Original V7 userland, utilities and Bourne shell trees present and manifest-verified (1,189 source files); original binaries execute in guest |
| Byte-identical TUHS V7 files | 377 of 1,265 checksummed historical files (29.8%) |
| V7/x86-modified or added historical files | 894 (70.7%) — Robert Nordier's IA-32 port |
| Historical source vs new ReUnix code | Clearly separated by directories and headers; modern additions are documented as new |
| System V lineage | USL SVR4.2 submodule pinned; UnixWare 1.0 SVR4.2-derived image verified booting; proprietary/licensing caveat recorded |
| Non-AT&T Unix core | None found in the V7 kernel/userland path; host tooling and test runners are not shipped as OS code |

## 9. Plain answer: is this genuine AT&T Unix?

**For the V7 track, yes at the source and lineage level.** The V7 kernel source,
C library, headers, shell, utilities and development tools in `kernel/`,
`userland/`, `utils/` and `shell/` are genuine Research Unix V7 source imported
from TUHS / Robert Nordier's V7/x86 port, with SHA-256 manifests (1,265 files
verified, 377 byte-identical to unmodified V7) and preserved Caldera
copyright/license notices. The bootable ReUnix V7 image runs original V7
programs and its kernel descends directly from that V7/V7x86 source.

**What is not historical:** ReUnix's C11 kernel, drivers, mmap/socket/PTY/poll
extensions, POSIX shim, UDE desktop, build/test tooling, and the modern
desktop components are new or third-party additions. They do not erase the
historical foundation, but they must not be presented as Bell Labs code. The
System V track additionally uses genuine AT&T SVR4.2-derived material, subject
to unresolved USL licensing rights.

**What is not established by this audit:** ReUnix is **not** a certified UNIX
system, is **not** certified POSIX, and is **not** SUSv5 conformant. Source
authenticity is not standards certification.
