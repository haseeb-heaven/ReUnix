# V7/x86 source inventory

The extracted V7/x86 source archive contains the complete working source boundary needed for the first bring-up. It is local under `reunix-materials/extracted/v7x86-source/source-tree/` and remains ignored until its upstream license and import strategy are reviewed.

A separate original-V7 mirror is also held at `reunix-materials/upstream/original-v7-v7-src/`, with an archive at `reunix-materials/upstream/original-v7-v7-src-c791eee.tar`. The mirror reports a case-collision warning on the current case-insensitive host filesystem, so the archive is the lossless preservation artifact for names such as `ssA`/`ssa`.

## Kernel and machine layer

- `usr/sys/` — kernel source, device code, configuration, machine headers, and system headers.
- `usr/boot/` — master boot record and PC boot assembly.
- `usr/include/` — V7/V7x86 public headers and ABI definitions.
- `usr/lib/` — system libraries, startup objects, and runtime support.

## Original userland

- `usr/src/cmd/sh/` — original V7 shell source.
- `usr/src/cmd/` — original commands and development tools, including `as`, `cpp`, `make`, `sed`, `awk`, `lex`, `yacc`, `troff`, and more.
- `usr/src/libc/` — C runtime and system-call stubs.
- `usr/src/games/` — historical games and examples.
- `usr/ucb/` — V7/UCB user programs such as `vi`, `ex`, and `more`.
- `usr/doc/` and `usr/man/` — historical documentation where included.

## Import rule

Import the source as a pristine snapshot first. Build and boot that snapshot before C11 modernization. Keep original files and headers unchanged; place ReUnix changes in downstream copies, new adapters, or reviewable patches. Preserve `COPYRIGHT`, `usr/release/LICENSE`, `README`, and `RELNOTES` alongside the imported source.

