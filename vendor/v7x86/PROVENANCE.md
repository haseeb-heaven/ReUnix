# Robert Nordier V7/x86 Port Provenance

This directory records the exact provenance and SHA-256 checksums for every file
in `kernel/`, `userland/`, `utils/`, and `shell/` that originated from or was
modified by Robert Nordier's V7/x86 0.8a IA-32 port. It contains no source code
of its own.

## Origin

- Upstream source: Robert Nordier's V7/x86 (`v7x86-0.8a`),
  http://www.nordier.com/v7x86
- Local mirror used for this import:
  `reunix-materials/extracted/v7x86-source/source-tree/` (ignored, not committed).
- Attribution & Licensing:
  - Original Research Unix V7 base: Bell Labs / AT&T (Dennis M. Ritchie, Ken
    Thompson), released under the Caldera UNIX V7/32V license (`COPYRIGHT`).
  - IA-32 port additions and modifications: Copyright (c) 1999-2007 Robert Nordier.

## Exact File Breakdown

Every historical file in `kernel/`, `userland/`, `utils/`, and `shell/` (1,271
files total in `vendor/unix-v7/MANIFEST.sha256`) is partitioned into two
disjoint manifests:

| Manifest | Scope | File count |
| --- | --- | ---: |
| `vendor/unix-v7/TUHS_V7_ONLY.sha256` | Byte-identical to unmodified TUHS Research Unix V7 | 377 |
| `vendor/v7x86/MANIFEST.sha256` | Added or modified by Robert Nordier's V7/x86 0.8a port | 894 |
| `vendor/unix-v7/MANIFEST.sha256` | Combined historical baseline (`377 + 894`) | 1,271 |

Within `vendor/v7x86/MANIFEST.sha256`:
- **824 files** (`v7x86-modified`) are modified versions of TUHS Research Unix V7 files.
- **70 files** (`v7x86-new`) are new IA-32-specific files introduced by Robert Nordier.

Per-file origin tags (`tuhs-v7`, `v7x86-modified`, `v7x86-new`) and mapped upstream
paths for all 1,271 files are recorded in `vendor/v7x86/FILE_ORIGIN.tsv`.

## Verification

Verify all 894 V7/x86 files against their recorded SHA-256 digests:

```sh
cd "$(git rev-parse --show-toplevel)"
shasum -a 256 -c vendor/v7x86/MANIFEST.sha256
```

Verify the 377 unmodified TUHS Research Unix V7 files:

```sh
shasum -a 256 -c vendor/unix-v7/TUHS_V7_ONLY.sha256
```
