# ReUnix filesystem tests

Scripted tests for the Research Unix V7 filesystem in the ReUnix IA-32 image.
They are self-checking and print `PASS`/`FAIL` lines; a SKIP exits with status 2
so `tests/run-tests.sh` records it as `BLOCKED`, never as `PASS`.

## Files

- `run-qemu-fs-tests.sh` — main QEMU runner. Builds `fs_probe` against the V7
  libc, boots temporary image copies, drives the serial shell with the V7
  `mkdir`/`rmdir`/`mv`/`ln`/`chmod`/`mount`/`umount`/`df`/`icheck`/`dcheck`/
  `fsck` commands, and verifies the kernel and host `v7fs_tool`.
- `fs_probe.c` — guest C11 probe binary. Subcommands: `basic`, `fill`,
  `accounting`, `persist-write`, `persist-read`, `write-target`, `read-target`,
  `write-trunc`, `read-trunc`, `crash-write`, `crash-check`.
- `serial-shell.profile` — replaces `/.profile` for normal sessions: mounts
  `/usr` (`/dev/hd0e`) and runs the V7 shell on the 8250 serial port.
- `serial-shell-nomount.profile` — recovery session profile without mounting
  `/usr`, so the crashed `/usr` filesystem can be repaired by `fsck`.

## Running

```sh
export REUNIX_MATERIALS=/absolute/path/to/reunix-materials
./tools/build-reunix-image.sh          # once
cmake -S . -B build && cmake --build build
./tests/filesystem/run-qemu-fs-tests.sh
```

Logs are written to `build-x86/fs-tests/` (one serial log per session).

Host-side `v7fs_tool` tests are part of CTest (`tool-v7fs` in
`tests/tools/test_v7fs_tool.c`).

## Sessions

1. Core behaviour on a fresh image copy: file create/write/read/append,
   truncation, independent offsets, open-fd lifetime across unlink, hard links,
   cross-device links, permissions, large file (double indirect), sparse file,
   directory removal/reclamation, `mkdir`/`rmdir`/`mv`/`ln`/`chmod` shell
   checks, mount/umount of `/usr`, disk-full (`ENOSPC`) fill/recovery,
   free-space accounting cycles, `icheck`/`dcheck`, and host
   `v7fs_tool check`.
2. Reboot persistence: reads back files written on the root and `/usr`
   partitions, remounts `/usr`, and re-runs the checkers.
3. Data corruption: one data block of a `/usr` file is overwritten on the
   host; the read succeeds with altered bytes (V7 has no data checksums) while
   `icheck`/`dcheck` stay clean.
4. Truncated image: the image is truncated so a `/usr` file block lies past
   EOF; reading it returns `EIO`.
5. Interrupted write: QEMU is killed without `sync` while the probe writes a
   400-block file to `/usr/tmp`. The rebooted system boots, the checker reports
   the expected free-list/link inconsistencies, `fsck -y /dev/hd0e` repairs the
   filesystem, and the previously synced `/usr` data is still readable.
