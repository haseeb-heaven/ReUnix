# ReUnix Memory Management

This document records the memory map, physical memory discovery, the kernel
allocator, accounting rules, measured QEMU results and the limits of the
current IA-32 V7 kernel. It describes the ReUnix implementation under `os/`;
the pristine historical V7 sources in `kernel/` are unchanged.

## Physical memory map (IA-32)

- **Real mode / boot**: the boot loader loads `/unix` at physical `0x10000`.
  The kernel is linked at virtual `KBASE = 0x7fc00000` (`os/kernel/linker.ld`,
  `os/kernel/h/param.h`) and runs at virtual `KBASE + (phys - 0x10000)` until
  paging is enabled.
- **Early pages** (`os/kernel/conf/mch.S`), allocated from `kend` upward:
  - page 0: page directory (later reloaded from the boot allocation area)
  - page 1: user page table (PDE 0, first 4 MiB of user VA)
  - pages 2–5: core page tables for physical `0 .. 16 MiB` (PDE 256–259)
  - page 6: kernel page table (PDE 511)
  - page 7: `u.` area (`0x7ff9d000`)
  - page 8: kernel stack (`0x7ffa0000`)
  - page 9: framebuffer page table (PDE 512, linear framebuffer at `0x80000000`)
- **Direct physical window**: PDEs 256–510 map physical pages
  `0 .. 261119` linearly at `PHY = 0x40000000` (`VA = PHY + phys`). This is
  **1020 MiB = 261,120 pages** (`REUNIX_MAX_DIRECT_MAP_PAGES`). RAM above
  `1020 MiB` is reported by E820 as *detected* but is never mapped or
  allocated by the kernel.
- **Extra core page tables**: physical pages `256 .. 256 + extra_core_pts - 1`
  (starting at physical `0x100000`) back PDEs 260.. up to PDE 510 so the whole
  1020 MiB direct window is mapped. They are reserved out of the free pool at
  boot.
- **Kernel image and low reserved area**:
  - page 0 is never usable (real-mode IVT / null-page guard);
  - pages `16 .. btoc(kend) + 10` hold the kernel image, early page tables,
    `u.` area and kernel stack;
  - pages 160–255 (`640 KiB .. 1 MiB`) are the legacy VGA/BIOS hole and are
    absent from E820 usable maps.
- **Framebuffer**: mapped through PDE 512 at `0x80000000`; not part of the
  coremap.

### User virtual memory

- User VA is split in 4 MiB page-directory slots. `pdir[0]` (VA `0 .. 4 MiB`)
  holds text, data and stack page tables built by `estabur()`/`sureg()`.
  Text starts at VA 0, data follows, and the stack grows down from
  `USTK = 0x400000` (limited by `MAXUPRC`/`MAXMEM` accounting).
- `mmap()` (`os/kernel/sys/sys_mmap.c`) can map up to 4096 pages (16 MiB) per
  call in the range `2 MiB .. 64 MiB` using PDEs 1–15 (`EXTRA_PD_MAX = 16`).
  Those page tables are allocated from `coremap` once per PDE and kept in the
  kernel pool across context switches.
- `MAXMEM` (`os/kernel/h/param.h`) caps each process at 3072 pages (12 MiB)
  and `estabur()` rejects segments beyond `nt + nd + ns + USIZE > maxmem`.
- The swap map (`swapmap`) is a separate V7 map of 512-byte blocks over the
  configured swap device (`swapdev`, `nswap = 32000` blocks).

## Physical memory discovery (E820)

`os/kernel/conf/mch.S` calls BIOS `INT 0x15, EAX=0xE820` in real mode and
stores up to 32 24-byte entries; if E820 returns no entries it falls back to
`AH=0x88` (extended RAM above 1 MiB). `mch.S` computes `phymem` as the highest
usable page end capped at 261,120 pages.

`include/reunix/mem_discovery.h` implements the shared discovery algorithm:

1. Only E820 type 1 (`usable`) entries with at least one full 4 KiB page are
   counted. `detected_pages` is the sum of those pages across the complete
   64-bit map (including RAM above 4 GiB).
2. Pages are clipped to the direct-map limit (`phymem`, at most 261,120) and
   to the reserved set supplied by `machdep.c` (kernel, low memory, extra core
   page tables).
3. Remaining spans become the `coremap` free regions.

`os/kernel/sys/machdep.c` panics with
`reunix: no usable physical memory from E820` if discovery yields no usable
page, instead of booting with an empty allocator.

Boot banner (exact KiB):

```text
mem = <usable> KiB (detected=<E820 usable> KiB, usable=<kernel usable> KiB, reserved=<detected-usable> KiB)
```

## Core allocator

`os/kernel/sys/malloc.c` is the V7 first-fit extent-map allocator applied to
`coremap` in 4 KiB pages (`struct map { unsigned int m_size; unsigned int
m_addr; }`, `CMAPSIZ = 50` entries). `malloc(coremap, n)` returns the starting
page number; `mfree()` inserts the range in address order and coalesces with
adjacent left/right extents. Because page 0 is never free, a returned value of
`0` unambiguously means out of memory.

ReUnix hardening in `malloc.c`:

- both `malloc()` and `mfree()` walk at most `CMAPSIZ`/`SMAPSIZ` entries and
  stop safely instead of running past the map if the terminator is missing or
  the map is full;
- `mfree()` rejects `size <= 0` and free ranges whose `addr + size` wraps the
  32-bit page number space.

## Accounting rules

- **detected**: E820 type 1 pages (full pages only), full 64-bit map.
- **kernel-usable**: detected pages inside the 1020 MiB direct window (page 0
  excluded) minus kernel/BIOS/extra-page-table reservations. This is what
  `coremap` is initialized with.
- **reserved**: `detected - kernel-usable`. It covers kernel/BIOS/page-table
  reservations and all RAM above the 1020 MiB direct-map limit (for example,
  roughly 3 GiB of a 4 GiB QEMU guest).
- **free**: sum of `m_size` over every live `coremap` entry, sampled with
  interrupts off in `REUNIX_FB_IOCTL_GET_MEM_INFO` (`os/kernel/reunix/dev_fb.c`).
- **allocated**: `kernel-usable - free`, reported as `used_pages` by the ioctl.

The ioctl `REUNIX_FB_IOCTL_GET_MEM_INFO` (`struct reunix_mem_info`) is the only
userland memory source:

- `vmstat(1)` (`user/commands/vmstat.c`) prints `detected`, `reserved`,
  `usable`, `free` and `allocated` in KiB from that ioctl.
- UDE's `platform_v7.c` reads the same ioctl for its system widget and memory
  utility.
- `system-monitor` (`system-monitor/backends/memory_backend.c`, target build
  `REUNIX_V7_TARGET`) reads the same ioctl and now reports `total = usable`,
  `free = free`, `used = used_pages` and `Kernel/Reserved = detected - usable`
  so its numbers match the kernel and `vmstat`. Previously it treated
  `detected` as total and counted reserved pages as used, which showed 4 GiB
  total / ~3 GiB used on a 4 GiB guest even though only ~1 GiB is usable.

## Measured QEMU matrix

Measured with `tests/memory/run-qemu-memory-matrix.sh` on QEMU 11.2.0
`-M pc`, image `build-x86/reunix-0.0.4-x86.img` (IA-32, 4 KiB pages).
Each row boots a serial shell, runs `/usr/bin/vmstat`, and checks accounting
invariants. Exact output:

```text
PASS memory-16M detected=15868KiB reserved=404KiB usable=15464KiB allocated=88KiB free=15376KiB
PASS memory-32M detected=32252KiB reserved=420KiB usable=31832KiB allocated=88KiB free=31744KiB
PASS memory-128M detected=130556KiB reserved=516KiB usable=130040KiB allocated=88KiB free=129952KiB
PASS memory-512M detected=523772KiB reserved=900KiB usable=522872KiB allocated=88KiB free=522784KiB
PASS memory-1024M detected=1048060KiB reserved=5376KiB usable=1042684KiB allocated=88KiB free=1042596KiB
PASS memory-4096M detected=4193788KiB reserved=3151104KiB usable=1042684KiB allocated=88KiB free=1042596KiB
PASS memory-matrix
```

Summary:

| QEMU `-m` | Detected (KiB) | Reserved (KiB) | Kernel-usable (KiB) | Allocated (KiB) | Free (KiB) |
|---|---:|---:|---:|---:|---:|
| 16 MiB | 15868 | 404 | 15464 | 88 | 15376 |
| 32 MiB | 32252 | 420 | 31832 | 88 | 31744 |
| 128 MiB | 130556 | 516 | 130040 | 88 | 129952 |
| 512 MiB | 523772 | 900 | 522872 | 88 | 522784 |
| 1 GiB | 1048060 | 5376 | 1042684 | 88 | 1042596 |
| 4 GiB | 4193788 | 3151104 | 1042684 | 88 | 1042596 |

Note: `detected` is about 516 KiB smaller than the configured QEMU size for
every row because QEMU's E820 marks the low `0xa0000..0x100000` window (plus
one sub-page boundary) reserved and only type 1 pages count as detected.
`allocated` is 88 KiB at boot (`init`/kernel structures); kernel image and
page-table reservations are already excluded from `usable`.

## Limitations

- **4 GiB is not usable beyond ~1020 MiB.** On a 4 GiB QEMU guest the kernel
  detects 4,193,788 KiB, but only 1,042,684 KiB (1018.2 MiB) is kernel-usable;
  the other 3,151,104 KiB is reported as reserved because it is outside the
  IA-32 direct-mapped window (PDEs 256–510). There is no high-memory mapping,
  no PAE/LREM/64-bit kernel support, and no way for the current kernel to use
  RAM above 1020 MiB.
- User VA is limited to 64 MiB (`pdir[0..15]`); a single `mmap` is capped at
  16 MiB, and 15 extra page tables are retained for the lifetime of the kernel
  rather than freed per process.
- Per-process memory is capped at `MAXMEM` = 12 MiB by the V7 segment model.
- The page-table flood, stack-growth and `mmap` placement checks use the
  process's segment bounds but do not reserve future stack growth against an
  adjacent `mmap`; a process that grows its stack into an existing mapping can
  have the stack PTE overwrite the mapping's PTE.
- `coremap` has 50 extents; allocator hardening prevents overruns but a map
  full of fragmented extents can reject a free (leaking pages) rather than
  coalescing.
- Swap is a fixed 32,000-block V7 swap map; memory and swap accounting are
  separate.
- Unsupported configurations: if QEMU cannot allocate a requested guest size
  the matrix script reports `UNSUPPORTED` and exits 2 (never PASS); if E820
  delivers no usable pages the kernel panics at boot rather than continuing.
