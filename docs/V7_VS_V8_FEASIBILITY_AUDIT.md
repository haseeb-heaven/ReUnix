# Research Unix V7 vs. V8 Feasibility Audit

**Status:** Decision Record (No kernel baseline changes applied)  
**Target Architecture:** 32-bit IA-32 (`i386` / PC-compatible)  
**Current Baseline:** Research Unix V7 via Robert Nordier's V7/x86 (`v7x86-0.8a`)

---

## 1. Executive Summary and Recommendation

**Recommendation:** **Keep Research Unix V7 (`V7/x86`) as the ReUnix IA-32 kernel and userland baseline.** Do **not** merge Research Unix V7 and V8 kernels, and do **not** replace the V7/x86 kernel baseline with V8.

Research Unix V8 (1985) is a landmark Bell Labs release with major historical innovations (Streams, `/proc`, and host support for the Blit graphics terminal). However, V8 was built exclusively for **DEC VAX-11** hardware on a **32-bit VAX virtual-memory (32V) lineage**, whereas V7 already has a complete, working, bootable IA-32 port (`v7x86-0.8a`) integrated into ReUnix (`os/kernel/` and `os/user/`). Porting the V8 kernel to IA-32 would require rewriting VAX virtual memory, VAX interrupt/trap assembly, and Streams/VAX device drivers from scratch—delaying bootability and desktop progress for little practical gain.

Selective **non-kernel** V8 userland concepts or individual utilities may be evaluated later only after separate source/license verification and explicit project-owner approval.

---

## 2. Architecture Comparison: Research Unix V7 (V7/x86) vs. Research Unix V8

| Dimension | Research Unix V7 (`V7/x86` baseline) | Research Unix V8 (Bell Labs, 1985) |
| --- | --- | --- |
| **Target ISA** | Originally PDP-11/45 & /70; already ported to **IA-32** in `v7x86-0.8a` (`os/kernel/`, `kernel/`) | **VAX-11/750 & VAX-11/780 only**; no IA-32 port exists |
| **Memory Management** | Swapping (`expand`, segment descriptors) already adapted to IA-32 protected mode (`os/kernel/conf/mch.S`) | VAX 512-byte demand paging, VAX PTE layout (`P0`/`P1`/`S0` space), `mtpr`/`mfpr` TLB registers |
| **I/O & Terminal Model** | Classic `bdevsw` / `cdevsw`, `clist` tty discipline (`dev_fb.c`, `dev_input.c` already working) | **Streams** (`streamio.c`, line disciplines, `mpx` network/terminal multiplexing) |
| **Process Inspection** | `ps` / `pstat` via `/dev/mem` and `/dev/kmem` | `/proc` virtual filesystem (`procfs` for process address-space access) |
| **System Calls** | ~50 classic V7 syscalls (`os/kernel/sys/sysent.c`), already wired to `int 0x30` | Extended syscall table with `select`-like `poll`/Streams `ioctl`s, `mount` FS types, `/proc` hooks |
| **Boot Path** | Working IA-32 BIOS boot (`boot` + `/unix` -> `/etc/init` -> UDE) | VAX console/TU58/RL02/RM03 bootblocks (`vmb.exe` / VAX `boot`) |
| **Toolchain Assumptions** | C11 Clang `-m32` freestanding build already operational in `os/Makefile` | PCC VAX-11 compiler idioms, VAX `asm()` inline traps, VAX PCB/SCB structures |

---

## 3. The Blit (`mpx` / Jerq) Architecture vs. PC-Integrated Desktop

A common misconception is that V8 includes a PC-style framebuffer desktop that can be dropped onto x86 hardware. In reality, the **Blit** (AT&T 5620 / DMD) was a **two-processor distributed architecture**:

1. **Terminal Side (Motorola 68000, separate hardware):**
   - The Blit hardware contained a Motorola 68000 CPU, 256 KB RAM, a `800x1024` 1-bit display, and a 3-button mouse.
   - It ran standalone **68000 firmware** implementing `bitblt` and overlapping `layers` directly on the terminal's own CPU.
2. **Host Side (VAX running Research Unix V8):**
   - The VAX communicated with the Blit over an **RS-232 serial line** (typically 9600–19200 baud) using V8 **Streams** and the `mpx` protocol multiplexer.
   - The V8 kernel never rendered pixels or drove a local PC VGA/VBE linear framebuffer; it multiplexed byte streams between host `sh`/programs and the external 68000 terminal.

**Implication for ReUnix:**
- ReUnix runs directly on single-machine IA-32 PC hardware with a VBE linear framebuffer (`/dev/fb0`), PS/2 keyboard (`/dev/kbd`), and PS/2 mouse (`/dev/mouse`).
- UDE (`gui/ude/`) is already an integrated C11 desktop running natively on `/dev/fb0` above the V7/x86 kernel. Adopting V8 would not supply an IA-32 framebuffer desktop.

---

## 4. Source Availability, Provenance, and Licensing

- **Upstream V8 Archive:** Preserved by The Unix Heritage Society (TUHS) at <https://www.tuhs.org/Archive/Distributions/Research/Dennis_v8/>.
- **Licensing Status:**
  - Research Unix V7 (`kernel/`, `userland/`, `utils/`, `shell/`) is covered by the **Caldera UNIX V7/32V license** (`COPYRIGHT`) alongside Robert Nordier's **V7/x86 (`v7x86-0.8a`)** notices—both audited and checksum-verified in `vendor/unix-v7/` and `vendor/v7x86/`.
  - Research Unix V8 was released later under separate AT&T / Bell Labs / Alcatel-Lucent historical distribution terms (`v8` is **not** covered by the Caldera 32V/V7 grant in the same way, and some files carry distinct historical notices or incomplete build scripts).
- **Completeness:** TUHS V8 snapshots require VAX-specific hardware emulation (e.g., SIMH VAX) and lack an IA-32 `locore`, BIOS bootloader, or PC driver layer.

---

## 5. Component-Level Dependency & Porting Matrix

| V8 Component | Kernel Dependency | IA-32 Porting Effort | Source / License Verification | Recommendation |
| --- | --- | --- | --- | --- |
| **V8 Kernel Core (`sys/`)** | Total (VAX-11 ISA, PCB, SCB) | Very High (6–12+ months; full rewrite of `mch.S`, trap, clock, MMU) | TUHS `Dennis_v8`; distinct AT&T terms | **Do not port** |
| **V8 VAX VM / Paging** | Total (VAX 512B PTEs, `P0`/`P1`/`S0`) | Very High (complete x86 PDE/PTE page fault subsystem needed) | TUHS `Dennis_v8` | **Do not port** |
| **V8 Streams (`streamio`)** | High (deeply tied to V8 tty/net/mem) | High (breaks V7 `cdevsw`/`clist` ABI & drivers) | TUHS `Dennis_v8` | **Do not port** |
| **V8 `/proc` Filesystem** | High (V8 inode/mount/VAX VM hooks) | High (requires VFS/inode extensions in V7 kernel) | TUHS `Dennis_v8` | **Defer / Skip** |
| **Blit `mpx` / 68k Firmware** | Host `mpx` needs Streams; firmware is 68000 | Not applicable to PC VBE LFB | External 68k firmware + host `mpx` | **Do not port** |
| **V8 Shell / Userland Tools** (`awk`, `sed`, `egrep`, `pic`, `sam` lineage) | Low (mostly POSIX-like syscalls, some V8 extensions) | Low–Medium (C11 cleanup + V7 libc adaptation) | Must verify per-file TUHS V8 notice & license before import | **Optional future study only** |

---

## 6. Engineering Cost, Risk, and Maintenance Comparison

- **Continuing on V7/x86 (`v7x86-0.8a` + ReUnix drivers):**
  - **Working today:** Boots in QEMU (`reunix-0.0.2-x86.img`), runs `/unix`, `/dev/fb0` (`1280x720x32`), `/dev/mouse`, `/dev/kbd`, and the `UDE` C11 desktop (`UTerminal`, `UFiles`, `UEditor`, `UApps`).
  - **Low risk:** Every kernel change is isolated under `os/kernel/reunix/` while keeping `kernel/`, `userland/`, `utils/`, `shell/` intact and SHA-256 verified.
- **Switching or Merging V8:**
  - **High regression risk:** Breaks bootability, requires re-implementing VAX paging on IA-32 `i386` CR0/CR3, breaks all existing `v7_syscalls.S` and `v7fs` assumptions, and introduces license-boundary complexity.

---

## 7. Governance and Approval Gate

- **No production code or kernel baseline was modified by this audit.**
- Any future proposal to change the kernel baseline or import any specific V8 userland file must:
  1. Name the exact file(s) from TUHS `Dennis_v8`,
  2. Verify the per-file license and compatibility with ReUnix's provenance rules, and
  3. Receive explicit separate approval from the project owner before any code import.
