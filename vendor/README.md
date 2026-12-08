# Upstream source boundary

This directory is the provenance boundary for source imported into ReUnix.

```text
vendor/
├── unix-v7/         provenance and checksums for the TUHS Research Unix V7 base (`TUHS_V7_ONLY.sha256`, combined `MANIFEST.sha256`)
├── v7x86/           provenance and checksums for Robert Nordier's V7/x86 0.8a port (`MANIFEST.sha256`, `FILE_ORIGIN.tsv`)
├── third_party/     reviewed GUI and utility libraries with original licenses
└── patches/         reviewable downstream patches only
```

The original Research Unix V7 source code itself lives at the repository root
so it is easy to read and use:

- `kernel/` — V7 kernel, system calls, drivers, configuration, headers
- `userland/` — V7 C library, support libraries, startup code, public headers
- `utils/` — V7 commands, tools, and games
- `shell/` — V7 Bourne shell

Each of those directories starts with a `NOTICE.md` that marks its contents as
Original V7 Unix Code. `vendor/unix-v7/PROVENANCE.md` maps each directory to its
V7 source path, and `vendor/unix-v7/MANIFEST.sha256` proves the imported files
are byte-for-byte unchanged.

Historical kernel and userland files must remain readable and attributable. Do
not silently replace them with new implementations.
