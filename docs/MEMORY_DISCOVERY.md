# ReUnix Physical Memory Discovery and Reporting

## Terminology
- **QEMU-assigned RAM (`-m`)**: Virtual machine memory configured on the hypervisor command line (`32M`, `128M`, `512M`, `1G`, `4G`).
- **Detected Physical RAM**: Total usable (`E820 type 1`) memory reported by BIOS `INT 0x15, EAX=0xE820` (with `AH=0x88` fallback if `E820` returns 0 entries).
- **Kernel-Usable RAM**: Detected RAM within the IA-32 32-bit direct-mapped physical window (`0x40000000`–`0x7fbfffff`, up to `1020 MiB` = `261,120` 4 KiB pages across PDEs `256..510`) minus reserved ranges:
  - Page `0` (real-mode IVT / null-page guard)
  - Pages `16 .. btoc(kend) + 10` (kernel image + early page tables)
  - Pages `160 .. 255` (`640 KiB .. 1 MiB` BIOS/VGA hole)
  - Pages `256 .. 256 + extra_core_pts - 1` (dynamically allocated core page tables above `16 MiB`)
- **Currently Free RAM**: Sum of live `m_size` entries in the kernel `coremap` allocator (`unsigned int` fields in `os/kernel/h/map.h`), queried via `REUNIX_FB_IOCTL_GET_MEM_INFO`.

## Hardware / Architecture Limits
- Because the V7/x86 kernel maps `KBASE` at `0x7fc00000` and `PHY` at `0x40000000`, the direct-mapped physical window is **1020 MiB** (`261,120` pages). On machines with `>= 1 GiB` or `4 GiB` RAM, BIOS `E820` still accurately reports full **Detected RAM**, while **Kernel-Usable RAM** is truthfully capped at `1020 MiB` (minus reserved pages) and **Reserved RAM** accounts for the remainder.
- If `REUNIX_FB_IOCTL_GET_MEM_INFO` is unavailable, `Unix - Monitor` reports `Physical Memory: Unavailable` instead of a hardcoded constant.

See `docs/MEMORY_MANAGEMENT.md` for the measured 16 MiB–4 GiB matrix, allocator hardening, and the 4 GiB direct-map limitation.
