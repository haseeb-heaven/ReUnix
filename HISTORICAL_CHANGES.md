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

## C11 Kernel Modernization (`os/kernel/`)

- Upstream source: `kernel/` (TUHS Unix V7 + Robert Nordier V7/x86 0.8a). The pristine `kernel/` directory remains byte-identical and untouched.
- Downstream tree: `os/kernel/` (`conf/`, `h/`, `sys/`, `dev/`).
- Changed functions & mechanical updates:
  - Converted all K&R function definitions, implicit `int` return types, and implicit parameter types across `os/kernel/sys/*.c` and `os/kernel/dev/*.c` to C11 prototypes (`os/kernel/h/kproto.h`, `os/kernel/h/conf.h`, `os/kernel/h/callo.h`, `os/kernel/h/tty.h`).
  - Replaced `adx = &fmt + 1` in `os/kernel/sys/prf.c:printf()` with `__builtin_va_list` for Clang C11 varargs correctness, and printed `panic:` before `update()`.
  - Added `Thompson-Ritchie Kernel -- ReUnix` attribution banner in `os/kernel/sys/machdep.c:startup()` and COM1 (`0x3f8`) serial mirror in `os/kernel/sys/prf.c:kputchar()`.
  - Adapted `os/kernel/conf/mch.s` to `os/kernel/conf/mch.S` for Clang/LLVM IA-32 ELF assembler (AT&T `%reg` syntax, dynamic TSS base relocation, `trap:` -> `trap_entry:`, reserved page directory slot 512 for linear framebuffer). Updated `machdep.c:startup()` to reserve 10 initial pages (`btoc(kend) + 10`).
  - Added `os/kernel/conf/c.c` (generated from `hd0conf`) and `os/kernel/linker.ld` (`0x7fc00000`).
- Classification: mechanical C11 modernization plus minimal boot/diagnostic/page-table extensions; original V7 algorithms, syscalls, scheduler, buffer cache, and filesystem semantics preserved.
- Why an adapter was insufficient: K&R C syntax and Nordier `as` assembly syntax cannot be compiled by Clang/LLVM C11 without a downstream modernized copy.
- Tests and regression results: Built `build-x86/unix` via `tools/build-kernel.sh` + `elf2aout --magic 0410`; booted in `qemu-system-i386`, verified serial log (`Thompson-Ritchie Kernel -- ReUnix`, `mem = 14016512`) and interactive `#` shell (`ls`, `date`). `vendor-v7-sources` SHA-256 check remains 100% passing.
