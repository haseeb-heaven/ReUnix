# UMonitor — ReUnix Native System Monitor

UMonitor is ReUnix's native C11 graphical System Monitor integrated into ReUnixUI (UDE).

## Historical Attribution & Design Lineage

UMonitor's telemetry collection and delta-accounting model is inspired by **AT&T UNIX System V Release 4** system activity and process utilities:

- **`sar(1)` / `sadc(1M)`** (`cmd/sa/sar.c`, `cmd/sa/sadc.c`): Periodic sampling of kernel `sysinfo` / `dk_time` tick counters and computing utilization percentages from consecutive counter deltas.
- **`sadp(1M)`** (`cmd/sa/sadp.c`): Disk transfer and word-throughput activity profiling.
- **`ps(1)`** (`cmd/ps/ps.c`): Process table inspection, state mapping, priority/nice reporting, and UID-based authorization.

All UMonitor source files are new C11 implementations written for ReUnix (`/* ReUnix project code; not part of original Research Unix V7. */`), not copies of SVR4 source code.

## Native ReUnix Kernel Interfaces (`REUNIX_V7_TARGET`)

ReUnix preserves Research Unix V7's kernel without Linux `/proc`. To expose real kernel telemetry safely to userland, `os/kernel/reunix/dev_fb.c` implements three ioctls defined in `include/reunix/v7_devices.h`:

| Ioctl | Struct | Kernel Source Data |
|---|---|---|
| `REUNIX_FB_IOCTL_GET_CPU_STAT` (`0x5206`) | `struct reunix_cpu_stat` | `dk_time[0..31]`, `dk_numb[0..2]`, `dk_wds[0..2]`, `time`, `fb_boot_time`, `HZ`, `nswap`, `swapmap[]`, `proc[]` |
| `REUNIX_FB_IOCTL_GET_PROCS` (`0x5207`) | `struct reunix_proc_table` | Active entries in `proc[0..NPROC-1]` (`p_pid`, `p_ppid`, `p_uid`, `p_pgrp`, `p_stat`, `p_pri`, `p_nice`, `p_cpu`, `p_time`, `p_size`, `p_flag`) |
| `REUNIX_FB_IOCTL_GET_MOUNTS` (`0x5208`) | `struct reunix_mount_table` | Mounted superblocks in `mount[0..NMOUNT-1]` (`s_fsize`, `s_tfree`, `s_isize`, `s_tinode`, `s_ronly`, `s_fname`, `s_fpack`) |

Physical memory pages (`detected_pages`, `usable_pages`, `free_pages`, `used_pages`) continue to use `REUNIX_FB_IOCTL_GET_MEM_INFO` (`0x5203`).

## Honesty Policy for Unavailable Hardware/OS Metrics

UMonitor never fabricates metrics:
- **CPU Frequency**: Marked `"N/A (not exposed)"` when the kernel/hardware does not report CPU clock frequency.
- **Thread Count**: Marked unavailable (`threads_available = false`) on V7 single-threaded processes.
- **Network Interfaces (V7/x86)**: `network_backend.c` reports `available = false` with `"Unavailable: No network interface driver in ReUnix V7/x86"` until a V7 network driver exists.

## Architecture

```
system-monitor/
  include/   sampler.h, cpu.h, memory.h, process.h, storage.h, network.h, monitor.h
  core/      sampler.c, cpu.c, memory.c, process.c, storage.c, network.c, system_info.c, monitor.c
  backends/  unix_kernel.c, process_backend.c, memory_backend.c, storage_backend.c, network_backend.c
  ui/        dashboard.c, cpu_view.c, memory_view.c, process_view.c, storage_view.c, network_view.c, graphs.c
  tests/     test_cpu.c, test_memory.c, test_process.c, test_storage.c, test_network.c
```

## Build & Verification

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
make -j4 && make test && make x86-image
```
