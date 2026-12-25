# System V Release 4.2 source manifest

Provenance record for the AT&T / USL UNIX System V Release 4.2 source tree integrated into the
ReUnix System V track (issues #62 and #61). This document covers only the System V source
boundary; the Research Unix V7 line (`kernel/`, `userland/`, `utils/`, `shell/`,
`vendor/unix-v7/`, `vendor/v7x86/`) is untouched.

## Integrated source

| Field | Value |
|---|---|
| ReUnix path | `vendor/sysv/usl-svr42` |
| Integration method | git submodule (gitlink pinned to one commit; source is not copied into ReUnix history) |
| Fork | <https://github.com/haseeb-heaven/usl-svr42> (fork of <https://github.com/calmsacibis995/usl-svr42>) |
| Pinned commit | `fe51183e3855ff974c1d0ecd38b8e9e00896ca36` (`main`, "Restored destroyed filenames (#1)", Stefanos Stefanidis, 2026-01-07) |
| Upstream self-description | `README.md`: "The UNIX System V Release 4.2 source code" |
| Size | 18,621 files, 10,317 `.c`/`.h` files, ~190 MB working tree |
| Sibling fork (not yet integrated) | <https://github.com/haseeb-heaven/svr4-src> (SVR4 v3) |

Initialize or verify the pinned tree with:

```sh
git submodule update --init vendor/sysv/usl-svr42
git submodule status vendor/sysv/usl-svr42   # must show fe51183e3855ff974c1d0ecd38b8e9e00896ca36
```

Do not move the pin without recording the new commit here and re-running the buildability
probe in `docs/SYSV_SOURCE_MAP.md` / `docs/evidence/sysv-kde-eval/sysv-source-build-probe.txt`.

## Licensing and provenance caveat

The tree has **no license or copying file** at its root and is **not open source**. It is
UNIX System Laboratories / AT&T proprietary historical source whose rights are unresolved.
Observed notice counts (`grep -rIl` over the checked-out commit):

| Marker | Files |
|---|---|
| `UNPUBLISHED PROPRIETARY` | 12,482 |
| `UNIX System Laboratories` copyright text | 12,523 |
| `AT&T` copyright text | 12,679 |
| `MIT` notice text (X11R5 and compat portions) | 772 |
| `Permission is hereby` | 11 |

The owner directed that the AT&T GitHub source be forked and integrated directly as the
System V base. That direction is recorded here, together with the unresolved-rights caveat:

- The only ReUnix-committed representation is the submodule pointer and this documentation.
  No USL source file is copied into ReUnix history by this change.
- Treat the source as a research / historical integration base. Do not publish compiled
  binaries, images, or redistributed source derived from it until the rights question is
  resolved.
- Preserve every historical copyright and `#ident` notice verbatim. Any downstream change
  to historical behavior must be recorded in `HISTORICAL_CHANGES.md`.
- Individual X11R5 files that carry MIT notices keep those notices; their absence elsewhere
  does not imply a project-wide license.

## Provenance boundary

```text
vendor/
├── unix-v7/          Research Unix V7 provenance (unchanged)
├── v7x86/            V7/x86 provenance (unchanged)
├── third_party/      reviewed third-party libraries (unchanged)
└── sysv/
    └── usl-svr42/    AT&T / USL SVR4.2 submodule (this manifest)
```

The source map for this tree is in [SYSV_SOURCE_MAP.md](SYSV_SOURCE_MAP.md). The concrete path
from the current binary UnixWare 1.0 + KDE 1.1.2 track to an SVR4.2 kernel rebuilt from source
is in [SYSV_REBUILD_PATH.md](SYSV_REBUILD_PATH.md).
