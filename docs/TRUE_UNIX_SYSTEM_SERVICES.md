# True Unix System Services (`/usr/bin/usvc`)

`os/user/cmd_usvc.c` is the ReUnix service supervisor for the V7 IA-32 track.
It is plain C11 userland on top of the preserved V7 kernel and `/etc/init`;
it does not replace `/etc/init` or require illumos SMF/Linux systemd.

## Service definitions

`/etc/usvc.conf` holds one service per line:

```
service <name> type=<daemon|oneshot> restart=<never|on-failure|always> \
        max=<N> delay=<ms> after=<dep1,dep2> cmd=<command line>
```

The image ships three defaults:

```
service syslogd type=daemon restart=always max=3 delay=500 cmd=/usr/bin/syslogd
service devmgr type=oneshot restart=never after=syslogd cmd=/usr/bin/devmgr sync
service netcfg type=oneshot restart=on-failure max=2 after=devmgr cmd=/usr/bin/netcfg apply
```

- `after=` declares dependencies; `usvc plan` computes the topological start
  order (cycles are tolerated and skipped).
- `oneshot` services are run to completion and their exit status is recorded;
  `daemon` services are forked, detached (`setsid`), logged to
  `/var/log/<name>.log`, and recorded in `/var/run/usvc/<name>.pid` +
  `/var/run/usvc/<name>.state`.
- A failed dependency prevents dependents from starting (`USVC_DEP_FAILED`,
  `USVC_START_ABORT`).

## Commands

- `usvc boot`: crash-recovery check (`/etc/.unclean` marker and stale PIDs),
  ordered startup of every configured service, writes the unclean marker, and
  launches the background restart supervisor.
- `usvc shutdown [--no-power]`: stops the supervisor, stops daemons in
  reverse dependency order (SIGTERM, then SIGKILL), calls `sync()`, removes
  the unclean marker and powers off through the ACPI syscall (`poweroff`).
- `usvc start <name>` / `usvc stop <name>` / `usvc restart <name>`.
- `usvc status [<name>]` / `usvc list` / `usvc plan [<name>]`.
- `usvc supervise <name>|--all [--cycles N] [--interval MS]`: restart loop
  implementing `restart=never|on-failure|always`, `max=` attempts and
  `delay=`. Emits `USVC_RESTART`, `USVC_GAVE_UP` and logs to
  `/var/log/usvc.log`.
- `usvc run <service> <exec_path>`: legacy foreground runner kept for the
  `kernel-os-services` test.

Runtime state lives in `/var/run/usvc/` (recreated on boot); logs live in
`/var/log/`. The supervisor records `USVC_*` evidence markers, and the four
QEMU suites `kernel-w5-core`, `kernel-w5-supervisor`, `kernel-w5-boot` and
`kernel-w5-net-time` exercise the full lifecycle.

## Companion system services

| Tool | Source | Purpose | QEMU evidence |
| --- | --- | --- | --- |
| `syslogd`, `logger` | `os/user/cmd_syslogd.c`, `cmd_logger.c` | AF_UNIX `/dev/log` datagram syslog, timestamped `/var/log/messages`, 32 KiB rotation | `kernel-w5-core`: two logged lines persisted and rotated log readable |
| `devmgr` | `os/user/cmd_devmgr.c` | kernel device inventory (syscall 73) + `/dev` node creation | `kernel-w5-core`: `total=11 present=10` (no NIC), nodes synced |
| `mountmgr` | `os/user/cmd_mountmgr.c` | `/etc/fstab` mounts with text `/etc/mtab`, `status`, `umount` | `kernel-w5-core`: `/usr` recognised via EBUSY, md0 mkfs + mount + umount |
| `netcfg` | `os/user/cmd_netcfg.c` | `/etc/net.conf` apply/show, writes `resolv.conf`, `hostname`, `net.state` | `kernel-w5-net-time` over NE2000 |
| `ntpdate` | `os/user/cmd_ntpdate.c` | SNTP client (UDP) setting kernel UTC via `stime()` | `kernel-w5-net-time` against `host_ntp_server.c` |
| `audioctl` | `os/user/cmd_audioctl.c` | `/dev/pcaudio` PC speaker tone control | `kernel-w5-core`: 660 Hz tone state |
| `lpd`, `lpr`, `lpq`, `lprm` | `os/user/cmd_lpd.c`, `cmd_lpr.c`, `cmd_lpq.c`, `cmd_lprm.c` | spool in `/usr/spool/lpd` and print to `/dev/lp` | `kernel-w5-core` with QEMU `-parallel file:`: job printed to host file |
| `ulimit`, `poweroff` | `os/user/cmd_ulimit.c`, `cmd_poweroff.c` | resource-limit show/set; ACPI poweroff/reset | `kernel-w5-core`, `kernel-w5-boot` |

Limitations (no USB, PC-speaker-only audio, parallel-only printing, no ACPI
suspend, no DHCP/DNS resolver, one-shot SNTP only) are listed in
`docs/DESKTOP_LIMITATIONS.md`.
