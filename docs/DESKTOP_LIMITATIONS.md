# ReUnix Desktop Limitations (W5 system services and hardware)

This document lists system-service and hardware facilities that ReUnix does **not** provide on the
IA-32 QEMU target, so that no facility is implied to exist without a driver and a reproducible test.
Each entry names what is supported instead and where the evidence lives. Implemented W5 services are
covered by `tests/kernel/run-qemu-w5-{core,supervisor,boot,net-time}-test.sh`.

## Hardware platform

The only supported target is the QEMU `pc` (i440fx) machine on IA-32 with the devices listed in
`docs/DRIVER_SUPPORT.md`: 8250 UART, PS/2 keyboard/mouse, Bochs VBE framebuffer, ATA PIO disk,
memory disk, NE2000 ISA NIC (`-device ne2k_isa`), PC speaker, and the PC parallel port. Anything not
in that list has no ReUnix driver.

| Facility | Status | What is unsupported / what exists instead |
| --- | --- | --- |
| USB | Not supported | No UHCI/OHCI/EHCI/xHCI host controller driver, no USB bus/core stack, no USB HID/storage/audio class drivers. Keyboards, mice and printers are PS/2 and parallel-port only. |
| Audio | PC speaker tones only | `/dev/pcaudio` (char major 12) drives PIT channel 2 and the 8255 speaker gate, so only single-channel square-wave tones are possible (`audioctl tone <hz> <ms>`). There is no AC'97, Intel HDA or Sound Blaster driver, no PCM/DAC streaming, no hardware mixer, no capture, and no audio server daemon. |
| Printing | Parallel port only | `/dev/lp` (char major 13) is a polled write-only driver for LPT1 at `0x378` with the busy/status handshake, verified with QEMU `-parallel file:<path>`. No USB or network printers, no ECP/EPP/IRQ mode, no page-description languages or filters (PCL/PostScript/PDF), no bidirectional status beyond the status register. |
| Power management | ACPI poweroff/reset only | Syscall 73 issues PIIX4 PM1a_CNT S5 (`outw(0x604, 0x2000)`) and reset. There is no suspend-to-RAM (S3), hibernate (S4), CPU-idle `hlt` policy, battery/AC status, thermal throttling or frequency scaling. Laptops and real ACPI tables beyond QEMU's PM1a are not targeted. |
| Device discovery | Boot-time inventory only | `devmgr` enumerates the kernel's compiled-in driver table (syscall 73) and creates missing `/dev` nodes. There is no devfs, no hotplug/event bus, no udev, and no general PCI enumeration (only the Bochs VGA BAR0 probe in `dev_fb.c`). Devices are fixed at build time. |
| Storage | V7 filesystem only | `mountmgr` mounts `/etc/fstab` entries and keeps a text `/etc/mtab`; `hd` ATA PIO and the RAM `md` disk are the block devices. No modern filesystem, no removable-media automount, no UUID/LABEL resolution, no quota management, no swap configuration UI. |
| Crash recovery | Service-state recovery only | `usvc boot` detects the `/etc/.unclean` marker and resets stale supervisor state; the historical `fsck`/`dcheck`/`icheck` tools remain available but are not run automatically against the root filesystem at boot, and there is no rescue shell, panic dump collection or kernel crash dump. |

## Services and networking

| Facility | Status | What is unsupported / what exists instead |
| --- | --- | --- |
| Service manager scope | Userland orchestration | `/usr/bin/usvc` is a userland supervisor started from the boot path; historical V7 `/etc/init` and `/etc/getty` remain PID 1 and the login path. There are no runlevels/targets, no socket activation, no cgroup resource control, no service sandboxing and no per-service user switching. |
| Network configuration | Static only | `netcfg apply` reads `/etc/net.conf` and applies address/netmask/gateway through the kernel netconf call; it writes `/etc/resolv.conf` and `/etc/hostname`. There is **no DHCP client**, no IPv6, no interface up/down or multiple interfaces, and no DNS resolver wired to the written `resolv.conf`. |
| Time synchronization | One-shot SNTP | `/usr/bin/ntpdate` sends an SNTP (RFC 4330) request over UDP and steps the kernel clock with `stime()`. There is no long-running NTP daemon, no clock discipline/slew, no authentication (NTS), and no timezone/DST database beyond `/etc/reunix_tz`. |
| Logging | Local syslog only | `syslogd` receives AF_UNIX datagrams on `/dev/log`, timestamps with the kernel UTC clock, writes `/var/log/messages` and rotates one generation at 32 KiB. There is no facility/priority routing, no remote syslog, no structured logging, no journal, and the kernel `printf` ring is not exposed as `/dev/kmsg` (kernel messages still go to the console and COM1 only). |
| Resource limits | Three limits enforced | The kernel enforces `RLIMIT_NOFILE`, `RLIMIT_NPROC` and `RLIMIT_FSIZE`. The other POSIX resources (`RLIMIT_AS`, `RLIMIT_DATA`, `RLIMIT_STACK`, `RLIMIT_CPU`, `RLIMIT_CORE`, `RLIMIT_RSS`) are reported by the shim but not enforced by the V7 kernel; there are no cgroups or per-user quotas. |
| Directory/configuration conventions | Single-tenant config files | Service definitions live in `/etc/usvc.conf`, mounts in `/etc/fstab`, networking in `/etc/net.conf`; there is no configuration database, dependency solver for packages, or runtime reload (edit and restart). |
