# ReUnix Kernel Architecture (V7 / IA-32)

Status: audit baseline `integration/v7-baseline` 6f0da84 plus the kernel-core
fixes on `feat/kernel-core-audit`. Target: IA-32 (i386), 32-bit x86 only.
This document describes the kernel that is actually built by
`tools/build-kernel.sh` and booted by `tools/build-reunix-image.sh` in QEMU.

## 1. Source layers and provenance

`os/kernel/` is the buildable downstream copy. The pristine historical trees
(`kernel/`, `userland/`, `utils/`, `shell/`, `vendor/unix-v7/`, `vendor/v7x86/`)
remain read-only per ADR-004.

The layers are:

1. **Research Unix V7 (TUHS)** — original algorithms, syscall set, buffer
   cache, inode/namei/filesystem, scheduler and the `user`/`proc` model.
2. **Robert Nordier V7/x86 0.8a port overlay** — IA-32 boot (`mch.s`), page
   tables, segmentation/TSS, trap stubs, `utab.c`, device drivers and hardware
   intrinsics. Per-file origin tags live in `vendor/v7x86/FILE_ORIGIN.tsv`.
3. **ReUnix modifications** — C11 modernization of the V7/x86 tree, the C11
   device table `os/kernel/conf/c.c`, `linker.ld`, diagnostic/serial mirror,
   memory-discovery and RTC helpers, and new drivers/syscalls
   (`os/kernel/reunix/*.c`, `sys_mmap.c`, `sys_poll.c`, `sys_socket.c`,
   `kproto.h`). Every behavioral change is recorded in `HISTORICAL_CHANGES.md`.

### Per-file classification (core kernel)

| Layer | Files |
| --- | --- |
| Pristine TUHS V7 content carried in `os/kernel/` | `h/pk.p` (only file tagged `tuhs-v7` in `vendor/v7x86/FILE_ORIGIN.tsv`; the rest of the V7 files were touched by the Nordier port before C11 modernization) |
| Nordier V7/x86 modified (55 files) | `conf/mch.S` (upstream `mch.s`), `conf/hd0conf`, `h/*` (except `kproto.h`), `sys/{acct,alloc,clock,fakemx,fio,iget,machdep,main,malloc,nami,pipe,prf,prim,rdwri,sig,slp,subr,sys1,sys2,sys3,sys4,sysent,text,trap,utab}.c` |
| Nordier V7/x86 new (5 files) | `conf/hd0conf`, `h/part.h`, `sys/utab.c` (plus `hd1conf`/`md0conf` not copied into `os/kernel/`), `mch.S` base |
| ReUnix new/modified | `conf/c.c` (C11 device table), `conf/mch.S` (Clang/LLVM AT&T syntax, E820 discovery, >16 MiB page tables, framebuffer PTE, IRQ 12, TSS relocation, copyin/copyout fix, `halt`), `linker.ld`, `h/kproto.h`, `sys/sys_mmap.c`, `sys/sys_poll.c`, `sys/sys_socket.c`, `reunix/{dev_fb,dev_input,pty}.c`, and all C11 modernization headers (`Changed Codebase (ReUnix project)`) |

### Provenance gaps found and recorded

The audit compared every `os/kernel/` file against
`vendor/v7x86/FILE_ORIGIN.tsv` and the Nordier source mirror. The following
files are tagged `v7x86-modified`/`v7x86-new` in the vendor manifest but do
not carry the 1999 Nordier copyright line in their own header:

- `h/`: `acct.h`, `callo.h`, `dir.h`, `fblk.h`, `file.h`, `filsys.h`, `ino.h`,
  `map.h`, `mount.h`, `mpx.h`, `mx.h`, `pk.h`, `prim.h`, `proc.h`, `stat.h`,
  `systm.h`, `text.h`, `timeb.h`
- `sys/`: `acct.c`, `alloc.c`, `fakemx.c`, `fio.c`, `nami.c`, `pipe.c`,
  `prim.c`, `slp.c`, `sys2.c`, `sys3.c`, `sys4.c`, `sysent.c`, `text.c`
- `conf/hd0conf` has no license/provenance comment at all.

They were not header-edited wholesale because several of those headers are
byte-identical to the V7/x86 mirror (an attribution change would be a
claim about authorship rather than a technical fix). Provenance is therefore
anchored by `vendor/v7x86/FILE_ORIGIN.tsv`, `vendor/v7x86/MANIFEST.sha256`
and this table. `h/kproto.h`, `conf/c.c`, `conf/mch.S` and `sys/*` files with
explicit `Changed Codebase (ReUnix project)` headers carry both the upstream
notice and the ReUnix modification marker where applicable.

## 2. Initialization order

The exact chain is:

```text
BIOS /boot loader -> os/kernel/conf/mch.S:_start (real mode)
  - E820 memory probe (32-entry table at e820_entries)
  - A20 enable, protected mode, flush bss, zero bootstrap pages 0..9
  - build page directory, user/core/kernel page tables, framebuffer PTE
  - enable paging, switch to linked address space (KBASE 0x7fc00000)
  - patch GDT TSS base, build the IDT (vectors 0..15,16,0x20..0x2f,0x30)
  - remap 8259 PIC (ICW1-ICW4), sti
  - set TSS esp0/ss0 (kstk = 0x7ffa0000, ss0 = KDATA)
  - call main()  (C entry; also responsible for /etc/init bootstrap)
  - after main returns (process 1 context): ltr, load user selectors,
    iret to ring 3 at EIP 0 (icode copies /etc/init)
main()                                    os/kernel/sys/main.c
  startup()                               os/kernel/sys/machdep.c
    - banner "Thompson-Ritchie Kernel -- ReUnix"
    - free usable pages from E820, excluding kernel, VGA hole, extra PTs
    - print "mem = ... KiB (detected/usable/reserved)"
  proc[0] bootstrap (p_addr = btoc(kend)+7, USIZE, SSYS)
  clkstart()                              (PIT HZ, spl0, readrtc)
    - print "REUNIX_RTC_OK utc=..."
  cinit()                                 (console/tty init)
  binit()                                 (buffer cache init)
  iinit()                                 (open rootdev, read superblock)
  rootdir = iget(rootdev, ROOTINO)        (NULL check, panic "root inode")
  u.u_cdir = iget(rootdev, ROOTINO)       (NULL check, panic "root cdir")
  reunix_protect_init()                   (protected inode table)
  print "REUNIX_ROOTFS_OK"
  newproc()                               (process 1 created)
  expand()/estabur()/copyout(icode)       (user bootstrap at VA 0)
  print "REUNIX_INIT_OK"
  return to user mode -> icode -> int 0x30 exec("/etc/init")
```

The serial log produced by `tools/test-boot.sh` after the fix shows each
milestone in order:

```text
Thompson-Ritchie Kernel -- ReUnix
mem = 31832 KiB (detected=31 MiB, usable=31 MiB, reserved=0 MiB)
REUNIX_RTC_OK utc=1798167061
REUNIX_ROOTFS_OK
REUNIX_INIT_OK
# echo REUNIX_BOOT_OK
```

`tests/boot/expected-markers.txt` now requires `REUNIX_ROOTFS_OK` and
`REUNIX_INIT_OK` in addition to the earlier banner/RTC/shell markers.

## 3. Memory map, segments and page tables

### GDT / selectors (os/kernel/conf/mch.S)

| Selector | Index | Use |
| --- | --- | --- |
| `0x08` (`TSS`) | 1 | 32-bit available TSS, base patched at runtime to `tss`, DPL3, limit `0x67` |
| `0x10` (`KCODE`) | 2 | flat ring-0 code, base 0, limit 4 GiB |
| `0x18` (`KDATA`) | 3 | flat ring-0 data |
| `0x23` (`UCODE`) | 4 | flat ring-3 code (RPL 3) |
| `0x2b` (`UDATA`) | 5 | flat ring-3 data (RPL 3) |

The TSS sets `esp0 = kstk` (0x7ffa0000) and `ss0 = KDATA`; every ring-3 to
ring-0 transition uses this single kernel stack. User interrupts switch to
the same stack.

### Virtual layout (32-bit)

| Range | Meaning |
| --- | --- |
| `0x00000000..0x003fffff` | user text/data/stack window (`USTK = 0x400000`); mapped by `upt` (PDE 0) |
| `0x01000000..0x04ffffff` | extra per-process `mmap` page tables (`EXTRA_PD_MAX = 16`, PDE 1..15) |
| `0x40000000..0x7fffffff` | direct physical map (`PHY = 0x40000000`); PDE 256..510 (up to 1020 MiB usable) |
| `0x7fc00000` | kernel image base (`KBASE`), mapped by PDE 511 (`kpt`) |
| `0x7ff99000` | framebuffer page table (`fbpt`, page 9; also PDE 512) |
| `0x7ff9a000` | page directory (`pdir`, page 0) |
| `0x7ff9b000` | user page table (`upt`, page 1) |
| `0x7ff9c000` | kernel page table (`kpt`, page 6) |
| `0x7ff9d000` | per-process `struct user` u-area (`U`, page 7) |
| `0x7ff9e000` | unmapped guard page (PTE 926) |
| `0x7ff9f000..0x7ff9ffff` | kernel stack page (PTE 927, physical page 8; top `kstk = 0x7ffa0000`) |
| `0x80000000..` | 4 MiB linear framebuffer mapping (`fbpt` PTE 921, PDE 512) |

Physical bootstrap pages (relative to page-aligned `kend`):

| Page | Contents |
| --- | --- |
| 0 | page directory |
| 1 | user page table (`upt`) |
| 2..5 | core page tables (physical 0..16 MiB direct map: PDE 256..259) |
| 6 | kernel page table (`kpt`, PDE 511) |
| 7 | initial u-area (`struct user`; `proc[0].p_addr`) |
| 8 | kernel stack |
| 9 | framebuffer page table |

Memory above 16 MiB is covered by additional page tables placed at physical
`0x100000` (`extra_core_pts` pages, reserved in `startup()`), installed at
PDEs 260..510 and capped at 1020 MiB. The VGA aperture (`0xa0000`, 96 pages)
is identity-mapped with PWT in `kpt`.

### E820 and reserved ranges

`mch.S` collects up to 32 E820 entries in real mode and computes `phymem`
(highest usable page, capped at 261120). `startup()` passes the E820 table to
`reunix_mem_discover()` with three reserved ranges: kernel/bootstrap pages
`16..btoc(kend)+10`, VGA `160..255`, and the extra page-table region
`256..256+extra_core_pts-1`. The result feeds `mfree(coremap, ...)`,
`maxmem` (clamped to `MAXMEM = 64*48` = 12 MiB/process) and the `mem =`
boot line.

## 4. IDT, vectors and trap-stub layout

The IDT (`ivt`) is generated from `idtctl` in `mch.S`; each entry is 8 bytes,
selector `KCODE` (0x10), type 0x8e (present, DPL0, 32-bit interrupt gate).

| Vectors | Stub | Purpose |
| --- | --- | --- |
| `0x00..0x07` | `intx00 + 4*n` | #DE, #DB, NMI, #BP, #OF, #BR, #UD, #NM (stub pushes vector, zero error code) |
| `0x08, 0x0a..0x0e` | `intx00 + 4*n` -> `trap_entry` | #DF, #TS, #NP, #SS, #GP, #PF — CPU pushes error code, stub pushes vector |
| `0x10` | `intx10` | #MF math fault |
| `0x20..0x2f` | `intx20 + 4*n` -> `call` | 8259 IRQ0..IRQ15 (PIC remapped to 0x20/0x28) |
| `0x30` | `intx30` -> `trap0` | system call, type 0xee (DPL3 so ring 3 can execute `int $0x30`) |

Vector 3 is patched to DPL3 (`ivt+(3*8)+5 = 0xee`) so `int3` is usable by
user code. Other vectors are DPL0; a ring-3 `int $0x0d` therefore raises #GP
(verified by `tests/kernel/run-qemu-kcore-test.sh`).

Every stub is 4 bytes (`push imm8` = 2 bytes, short `jmp` = 2 bytes), which is
why the IDT builder advances the handler address by 4 for each set bit in
`idtctl` masks (`0xfffe`, `0x8000`, `0xffff`, `0x8000`). The stack frame
presented to `trap(struct trap)` is laid out to match `struct trap` in
`os/kernel/h/reg.h`:

```text
[dev][pl][edi][esi][ebx][edx][ecx][eax][ds][es][num][err][eip][cs][efl][esp][ss]
```

The hardware/software frame is `[num][err][eip][cs][efl]([esp][ss])`; the
vector number is pushed by the stub, and non-error exceptions/IRQs synthesize
a zero error word in `trap0`/`call`.

## 5. Interrupt, exception and syscall flow

### Hardware IRQ path

1. CPU switches to ring 0 on the TSS stack, pushes `[ss, esp, efl, cs, eip]`,
   and enters the 4-byte stub; IF is cleared by the interrupt gate.
2. `call` adds the zero error slot; `call1` saves `es, ds, eax, ecx, edx, ebx,
   esi, edi` and loads kernel data selectors.
3. The vector is classified: `vector-0x20 < 0x10` is an IRQ; otherwise it goes
   directly to `inttbl[16] = trap`.
4. For IRQs, `call1` sends EOI to the master (and slave for IRQ >= 8),
   checks `pl` (allowed-interrupt mask). If the bit is allowed, it raises the
   priority to `ipltbl[irq]`, enables interrupts, and calls the handler
   (`clock`, `scrint`, `srintr`, `fdintr`, `mouseintr`, `hdintr`, `cdintr`,
   `stray`). If not allowed, the IRQ is marked pending in `iq`.
5. On return from the handler, the kernel drains pending IRQs in `unqint`
   when the mask allows, restores `pl`, registers and `iret`s. A returning
   user-mode interrupt also runs the `trap` entry to let signals/scheduling
   happen when `runrun` is set.

The 8259 is programmed ICW1=0x11, ICW2=0x20/0x28, ICW3=0x04/0x02,
ICW4=0x01 (8086 mode, no auto-EOI). Priority masks (`IPL0..IPL7`) are in
`mch.S`; `IPL4/5/6` clear bit 12 so IRQ12 (PS/2 mouse) is masked during
`spl5()`/`spl6()`. This is the documented ReUnix edit in
`HISTORICAL_CHANGES.md`. Spurious IRQ7/15 and IMR masking are not separately
handled (see limitations).

### Exception path

Exceptions enter `trap_entry`, which first checks the single `nofault` fixup
pointer (used by `fubyte`/`fuword`/`subyte`/`suword`/`copyin`/`copyout`). If
`nofault` is set the faulting frame is discarded and control returns to the
fixup (`iret` to `nofault`), otherwise `call1` calls `trap()` with the frame.

`trap()` maps exceptions for user processes to signals:

| Vector | Result |
| --- | --- |
| 0 #DE, 4 #OF, 5 #BR | SIGFPT (8) |
| 1 #DB, 3 #BP | SIGTRC (5) |
| 6 #UD, 9 coproc overrun | SIGINS (4) |
| 7 #NM | `panic("fpu not available")` |
| 8 #DF, 10 #TS, 11 #NP, 12 #SS, 13 #GP | SIGBUS (10) |
| 14 #PF | `grow(tr.esp)`; grow failure -> SIGSEG (11) |
| 15 (internal reschedule trap from `call1`) | `goto out` |
| 16 FP error | save `fstenv` word, SIGFPT |
| any kernel-mode trap | register/CR dump then `panic("trap")` |

Signals are delivered via `psignal()`/`issig()`/`psig()`/`sendsig()`.
`psig()` writes the synthetic call frame on the user stack and the next
`iret` enters the handler.

### System-call path

Ring-3 code executes `int $0x30` (see `os/user/v7_syscalls.S`); vector 0x30
has DPL3 and enters `call1`, which selects `inttbl[16] = trap` with
`PL = IPL0`. `trap()` then:

1. clears `u.u_error` and the carry/error bit in the saved EFLAGS;
2. reads the syscall number from saved `eax` (`sysent[tr.eax & 077]`);
3. reads `sy_narg` arguments from the user stack starting at `tr.esp + 4`
   with `fuword()` into `u.u_arg[5]`;
4. calls `(*callp->sy_call)()` inside `save(u.u_qsav)` (interruptible);
5. on `u.u_error != 0`, sets the user carry bit (`EBIT`) and returns the
   errno in `EAX`; otherwise returns `u.u_r.r_val1` in `EAX` and
   `u.u_r.r_val2` in `EDX`;
6. performs signal delivery, priority update, and preemption on return to
   user mode.

`sysent[]` is in `os/kernel/sys/sysent.c` (64 entries, numbers are masked with
`077`). The table is:

| # | Name | Handler | Args | Return? |
| --- | --- | --- | ---: | ---: |
| 0 | indir | nullsys | 0 | 0 |
| 1 | exit | rexit | 1 | 1 |
| 2 | fork | fork | 0 | 0 |
| 3 | read | read | 3 | 1 |
| 4 | write | write | 3 | 1 |
| 5 | open | open | 2 | 0 |
| 6 | close | close | 1 | 1 |
| 7 | wait | wait | 0 | 0 |
| 8 | creat | creat | 2 | 0 |
| 9 | link | link | 2 | 0 |
| 10 | unlink | unlink | 1 | 0 |
| 11 | exec | exec | 2 | 0 |
| 12 | chdir | chdir | 1 | 0 |
| 13 | time | gtime | 0 | 0 |
| 14 | mknod | mknod | 3 | 0 |
| 15 | chmod | chmod | 2 | 0 |
| 16 | chown | chown | 3 | 0 |
| 17 | break | sbreak | 1 | 0 |
| 18 | stat | stat | 2 | 0 |
| 19 | seek | seek | 4 | 1 |
| 20 | getpid | getpid | 0 | 0 |
| 21 | mount | smount | 3 | 0 |
| 22 | umount | sumount | 1 | 0 |
| 23 | setuid | setuid | 1 | 1 |
| 24 | getuid | getuid | 0 | 0 |
| 25 | stime | stime | 2 | 2 |
| 26 | ptrace | ptrace | 4 | 1 |
| 27 | alarm | alarm | 1 | 1 |
| 28 | fstat | fstat | 2 | 1 |
| 29 | pause | pause | 0 | 0 |
| 30 | utime | utime | 2 | 0 |
| 31 | stty | stty | 2 | 1 |
| 32 | gtty | gtty | 2 | 1 |
| 33 | access | saccess | 2 | 0 |
| 34 | nice | nice | 1 | 1 |
| 35 | ftime | ftime | 1 | 0 |
| 36 | sync | sync | 0 | 0 |
| 37 | kill | kill | 2 | 1 |
| 38 | switch | nullsys | 0 | 0 |
| 39 | setpgrp | nullsys | 0 | 0 |
| 40 | tell (obsolete) | nosys | 1 | 1 |
| 41 | dup | dup | 2 | 2 |
| 42 | pipe | pipe | 0 | 0 |
| 43 | times | times | 1 | 0 |
| 44 | prof | profil | 4 | 0 |
| 45 | poll (ReUnix) | sys_poll | 3 | 0 |
| 46 | setgid | setgid | 1 | 1 |
| 47 | getgid | getgid | 0 | 0 |
| 48 | sig | ssig | 2 | 0 |
| 49 | mmap (ReUnix) | sys_mmap | 1 | 0 |
| 50 | munmap (ReUnix) | sys_munmap | 2 | 0 |
| 51 | acct | sysacct | 1 | 0 |
| 52 | phys | sysphys | 3 | 0 |
| 53 | lock | syslock | 1 | 0 |
| 54 | ioctl | ioctl | 3 | 0 |
| 55 | readwrite | nosys | 0 | 0 |
| 56 | mpxchan | mpxchan | 4 | 0 |
| 57 | mprotect (ReUnix) | sys_mprotect | 3 | 0 |
| 58 | socketcall (ReUnix) | sys_socketcall | 1 | 0 |
| 59 | exece | exece | 3 | 0 |
| 60 | umask | umask | 1 | 0 |
| 61 | chroot | chroot | 1 | 0 |
| 62 | setprio (ReUnix) | setprio | 2 | 0 |
| 63 | futex (ReUnix) | sys_futex | 3 | 0 |

Extensions 45/49/50/57/58/62/63 are documented in `HISTORICAL_CHANGES.md`.
`nosys()` sets `EINVAL`; `nullsys()` returns success with `r_val1 = 0`.

## 6. Trap and panic diagnostics

- `printf()` in `os/kernel/sys/prf.c` mirrors every character to COM1
  (`0x3f8`) in addition to `putchar()` so headless QEMU logs work. The UART
  wait is bounded (`uart_wait()`, 100000 polls) so a missing/!ready UART
  cannot hang the kernel.
- A kernel-mode trap prints saved registers (`eax ecx edx ebx esi edi`),
  `esp` only for user-mode frames (the hardware does not push a user `esp`
  for kernel-mode exceptions), `cr0/cr2/cr3`, `eip/cs/eflags/err`, and the
  trap vector before calling `panic("trap")`.
- `panic()` records `panicstr`, prints `panic: <message>` plus the current
  `pid` and `comm`, calls `update()` to sync dirty buffers, prints
  `panic: halted`, and enters `halt()` (new `mch.S` helper: `cli` then an
  infinite `hlt` loop). The previous implementation returned to `idle()`
  with interrupts enabled, so timer IRQs could keep waking the machine.
- `tests/kernel/run-qemu-panic-test.sh` injects an NMI through the QEMU
  monitor after boot and asserts the diagnostic dump, `trap type 2`,
  `panic: trap`, and `panic: halted`.

## 7. Kernel-stack boundaries and user memory access

- The kernel stack is one 4 KiB page mapped at `0x7ff9f000..0x7ff9ffff`
  (top `kstk = 0x7ffa0000`). The preceding page (`0x7ff9e000`) is deliberately
  unmapped (`kpt` PTE 926 = 0), so a kernel-stack overflow takes a #PF and
  reaches the kernel panic path rather than silently overwriting the u-area.
- User-copy helpers in `mch.S`:
  - `fubyte`/`fuword`/`subyte`/`suword`: protected by the `nofault` fixup,
    check the user range and return `-1` on fault.
  - `copyin`/`copyout`: check user range through `ckr` (64 MiB user window)
    and (when `u_utab[3] != RW`) `ckw`; they copy exactly the requested byte
    count one byte at a time with a `nofault` fixup, and return 0 or -1.
    This fixes the previous dword-only loop, which truncated non-multiple-of-4
    copies (notably `TIOCGETC`/`TIOCSETC` with the 6-byte `struct tc`) and
    wrapped to 2^32 iterations when `count == 0`.

## 8. Known limitations

- Single kernel stack per process; 4 KiB is small for deep call chains.
  Stack overflow is caught by a guard page, but the resulting panic has no
  stack backtrace.
- Only the vectors listed in `idtctl` are populated; unused IDT entries are
  zero (a stray software `int` into them raises #GP and follows the normal
  path).
- The 8259 PIC has no spurious-IRQ7/15 detection and the IMR is not
  explicitly initialized; `stray()` only reports unexpected vectors.
- `nofault` is a single global fixup slot (uniprocessor, interrupt-gated),
  not reentrant.
- `copyin`/`copyout` can partially copy before a page fault returns `-1`.
- `trap()` prints `** SIGNAL n **` on every delivered user signal (historical
  diagnostic kept from V7/x86).
- The TSS I/O permission bitmap is not populated (IOPL remains 0).
- No SMP, no FPU lazy switching, and no x86-64/ARM abstraction (V7 track is
  IA-32 only).
- `timeout()`/`clock()` are V7-era fixed-size callout logic; the table is
  not dynamically sized (overflows panic).
- The V7 syscall ABI uses stack arguments and a carry-bit error flag; the
  `v7_syscalls.S` wrappers must follow that ABI (plain register syscalls are
  not supported).

## 9. Verification commands and evidence

Run from the repository root with
`REUNIX_MATERIALS=/Users/haseeb-mir/Documents/Code/ReUnix/reunix-materials`:

```sh
cmake -S . -B build && cmake --build build
ctest --test-dir build --output-on-failure          # 34/34 passed
./tools/verify-provenance.sh                        # 1265 historical files OK
./tools/build-kernel.sh                             # sha256 0c46ee4f...
./tools/build-reunix-image.sh                       # builds 0.0.4 image
./tools/test-boot.sh                                # PASS; log has milestones
./tests/kernel/run-qemu-kcore-test.sh               # PASS kernel-kcore-guard
./tests/kernel/run-qemu-panic-test.sh               # PASS kernel-panic-path
```

Regression evidence for the tty byte-copy fix: before the fix
`TIOCSETC`/`TIOCGETC` on the 6-byte `struct tc` returned
`bytes=1 2 3 4 85 85` (bytes 4-5 untouched); after the fix it returns
`bytes=1 2 3 4 5 6` and `TC_IOCTL_OK`.
