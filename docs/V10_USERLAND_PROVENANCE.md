# Research Unix V10 Userland Provenance & Integration

## Licensing & Provenance Policy

Research Unix V10 (`v10/`) is covered by historical academic/research licensing distinct from the Caldera-licensed Research Unix V7 baseline preserved in `kernel/`, `userland/`, `utils/`, and `shell/`. To ensure zero redistribution or licensing ambiguity:

- **No verbatim V10 source files were copied** into ReUnix.
- All 12 Priority 1 utilities under `user/commands/` are **clean-room C11 implementations** authored for ReUnix, using only V7-compatible syscalls and ReUnix's freestanding `os/user/v7_libc.c` interfaces.
- Original V7 commands, `/bin/sh`, kernel, and libc remain byte-identical and intact.

## Priority 1 Utilities Implemented (`user/commands/`)

| Utility | Destination | Implementation Notes |
|---|---|---|
| `cut` | `user/commands/cut.c` | `-c`, `-f`, `-d`, `-s`, range lists |
| `paste` | `user/commands/paste.c` | `-d`, `-s`, multi-file & `-` stdin |
| `head` | `user/commands/head.c` | `-n N` / `-N`, multi-file headers |
| `fold` | `user/commands/fold.c` | `-w N` / `-N`, `-s` space break, tab columns |
| `fmt` | `user/commands/fmt.c` | `-w N` / `-N`, paragraph reflow |
| `xargs` | `user/commands/xargs.c` | `-n`, `-t`, `v7_fork`/`v7_execve`/`v7_wait` on IA-32 |
| `dirname` | `user/commands/dirname.c` | Trailing slash normalization & root handling |
| `printenv` | `user/commands/printenv.c` | `environ` lookup and exit status |
| `strings` | `user/commands/strings.c` | `-n N`, `-o` octal offsets |
| `seq` | `user/commands/seq.c` | `LAST`, `FIRST LAST`, `FIRST INCR LAST`, `-s` |
| `cpio` | `user/commands/cpio.c` | Portable `070707` ASCII header (`-o`, `-i`, `-t`, `-v`) |
| `compress` | `user/commands/compress/compress.c` | 12-bit LZW `.Z` (`0x1f 0x9d`) compress/decompress |

## Priority 2 Evaluation

| Component | Compatibility & Dependency Assessment | Status |
|---|---|---|
| `hoc` | Needs `yacc`/expression parser + `libm` math hooks (`sin`, `cos`, `pow`) | Deferred |
| `mk` | Needs Plan 9-style recipe/process runner on top of `v7_fork`/`v7_execve` | Deferred |
| `libcurses` / `libtermlib` | Requires `/etc/termcap` + `ioctl` raw TTY (`gtty`/`stty`) integration | Deferred |
| `vmstat` | Requires kernel `coremap`/`vmeter` ioctl extensions | Deferred |
| `renice` | Requires V7 `nice()`/`setpriority` kernel syscall check | Deferred |

## Verification

- **Host CTest**: `tests/commands/test_v10_commands.sh` (`v10-userland-commands`) verifies all 12 utilities, pipes, exit codes, and error cases.
- **IA-32 V7 Image**: Compiled via `tools/build-ude.sh` and installed into `/usr/bin/*` on partition `e` via `tools/build-reunix-image.sh`.
