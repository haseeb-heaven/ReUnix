# Research Unix V10 Userland Provenance & Integration

## Licensing & Provenance Policy

Research Unix V10 (`v10/`) is covered by historical academic/research licensing distinct from the Caldera-licensed Research Unix V7 baseline preserved in `kernel/`, `userland/`, `utils/`, and `shell/`. To ensure zero redistribution or licensing ambiguity:

- **No verbatim V10 source files were copied** into ReUnix.
- All 18 Priority 1 utilities under `user/commands/` are **clean-room C11 implementations** authored for ReUnix, using only V7-compatible syscalls and ReUnix's freestanding `os/user/v7_libc.c` interfaces.
- Original V7 commands, `/bin/sh`, kernel, and libc remain byte-identical and intact.

## Priority 1 Utilities Implemented (`user/commands/`)

| Utility | Destination | Implementation Notes |
|---|---|---|
| `cut` | `user/commands/cut.c` | `-c`, `-f`, `-d`, `-s`, range lists |
| `paste` | `user/commands/paste.c` | `-d`, `-s`, multi-file & `-` stdin |
| `head` | `user/commands/head.c` | `-n N` / `-N`, multi-file headers |
| `tail` | `user/commands/tail.c` | `-n N` / `-N`, multi-file headers, `-` stdin; bounded ring buffer |
| `tail` | `user/commands/tail.c` | `-n N` / `-N`, multi-file headers, `-` stdin; bounded ring buffer |
| `fold` | `user/commands/fold.c` | `-w N` / `-N`, `-s` space break, tab columns |
| `expand` | `user/commands/expand.c` | `-t list` / `-N`, default 8-column stops |
| `unexpand` | `user/commands/unexpand.c` | `-a`, leading blanks by default |
| `fmt` | `user/commands/fmt.c` | `-w N` / `-N`, paragraph reflow |
| `xargs` | `user/commands/xargs.c` | `-n`, `-t`, `v7_fork`/`v7_execve`/`v7_wait` on IA-32 |
| `dirname` | `user/commands/dirname.c` | Trailing slash normalization & root handling |
| `printenv` | `user/commands/printenv.c` | `environ` lookup and exit status |
| `strings` | `user/commands/strings.c` | `-n N`, `-o` octal offsets |
| `seq` | `user/commands/seq.c` | `LAST`, `FIRST LAST`, `FIRST INCR LAST`, `-s` |
| `printf` | `user/commands/printf.c` | escape processing, `%s %c %d %i %u %o %x %X`, format reuse |
| `id` | `user/commands/id.c` | `-u -g -U -G -l`, passwd/group name lookup |
| `groups` | `user/commands/groups.c` | primary gid plus /etc/group memberships |
| `cpio` | `user/commands/cpio.c` | Portable `070707` ASCII header (`-o`, `-i`, `-t`, `-v`) |
| `compress` | `user/commands/compress/compress.c` | 12-bit LZW `.Z` (`0x1f 0x9d`) compress/decompress |

## Libraries (`userland/v10/`)

| V10 library | ReUnix location | Status |
|---|---|---|
| `libtermlib` | `userland/v10/libtermlib/termlib.c`, header `userland/v10/include/termlib.h` | Ported clean-room: `tgetent`, `tgetflag`, `tgetnum`, `tgetstr`, `tgoto`, `tputs`; exercised by `tput` against the real `/etc/termcap` in QEMU |
| `libcurses` | - | Deferred: needs the full termlib surface plus raw-TTY `ioctl` (`gtty`/`stty`) |
| `libpicfile` | - | Deferred: targets the AT&T 5620 (Jerq) graphics terminal protocol; no compatible display driver in ReUnix |
| `libdbm`, `libm`, `libmp` | existing `userland/libdbm`, `userland/libm`, `userland/libmp` | Evaluated: keep the working V7 copies; V10 versions are not imported without a compatibility and licensing review |

## Priority 2 Evaluation

| Component | Compatibility & Dependency Assessment | Status |
|---|---|---|
| `hoc` | Needs `yacc`/expression parser + `libm` math hooks (`sin`, `cos`, `pow`) | Deferred |
| `mk` | Needs Plan 9-style recipe/process runner on top of `v7_fork`/`v7_execve` | Deferred |
| `libcurses` / `libtermlib` | Requires `/etc/termcap` + `ioctl` raw TTY (`gtty`/`stty`) integration | Deferred |
| `vmstat` | Ported as `user/commands/vmstat.c` using the existing `/dev/fb0` CPU, memory and swap statistics | Done |
| `renice` | V7 kernel has no `setpriority`/`getpriority`; `nice(2)` only adjusts the caller | Deferred |
| `mk`, `lex`, `yacc`, `lint`, `ps`, `u9fs` | Need V10 development tools or kernel interfaces not present in V7 | Deferred |
| `libcurses`, `libtermlib` | Need `/etc/termcap` plus raw-TTY `ioctl` support | Deferred |
| `libpicfile`, `libmp`, `libm`, `libdbm` | Compare against existing `userland/` copies before importing | Deferred |

## Networking and IPC evaluation

| V10 component | Evaluation | Status |
|---|---|---|
| `v10/ipc/` | Uses V10 kernel IPC services (message queues, semaphores, shared memory) that the V7 kernel does not provide | Deferred; requires new kernel subsystems |
| `v10/netfs/` | Remote filesystem over the V10 networking stack; ReUnix V7 has no network stack | Deferred; not compatible with the current kernel |

## Headers

`userland/v10/include/` holds only headers for ported components (`termlib.h`). V7 headers are not overwritten.

## Verification

- **Host CTest**: `tests/commands/test_v10_commands.sh` (`v10-userland-commands`) verifies all 18 utilities, pipes, exit codes, and error cases.
- **IA-32 V7 Image**: Compiled via `tools/build-ude.sh` and installed into `/usr/bin/*` on partition `e` via `tools/build-reunix-image.sh`.
