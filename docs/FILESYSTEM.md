# ReUnix V7 Filesystem

This document describes the Research Unix V7 filesystem used by ReUnix on
IA-32: its on-disk format, allocator, directory and path rules, permissions,
hard links, mounts, consistency rules, disk-full behaviour, recovery, and
known limitations. The kernel implementation lives in `os/kernel/sys/{alloc,
bmap in subr,iget,nami,rdwri,sys2,sys3,sys4}.c`, `os/kernel/dev/{bio,hd}.c`,
and `os/kernel/h/{filsys,ino,inode,dir,mount,file}.h`. The pristine historical
sources remain under `kernel/` and `utils/`; the host image builder is
`src/tools/v7fs_tool.c`.

The design is the original V7 filesystem (superblock free list, i-list,
16-byte directory entries, 13 block addresses with indirect levels). ReUnix
does not replace it with another filesystem design.

## Disk and partition layout

`os/kernel/dev/hd.c` is the Nordier V7/x86 ATA driver. It reads the MBR
partition table (magic `0xaa55`, V7 partition type `0x72`) and also exposes the
V7/x86 pseudo partitions. The two filesystems used by the default image are:

| Partition | Device | Offset (512-byte sectors) | Size (sectors) | Mount point |
|---|---|---|---|---|
| `a` | `/dev/hd0a` (major 0, minor 56) | MBR base + 0 | 10000 | `/` (root) |
| `e` | `/dev/hd0e` (major 0, minor 60) | MBR base + 42000 | 255000 | `/usr` |

`src/tools/v7fs_tool.c` uses the same offsets and sizes to read and update an
image from the host.

Each filesystem block is 512 bytes (`BSIZE`). Within a partition:

| Block | Purpose |
|---|---|
| 0 | boot area (not used by the filesystem) |
| 1 | superblock (`struct filsys`) |
| 2 .. `s_isize - 1` | i-list: 8 `struct dinode` entries (64 bytes each) per block |
| `s_isize` .. `s_fsize - 1` | data and indirect blocks |

The i-list size is `s_isize`. Inode number `i` is at block
`(i + 15) >> 3`, slot `(i + 15) & 7` (`itod`/`itoo`). Inode 1 is reserved;
inode 2 is the filesystem root (`ROOTINO`).

## On-disk structures

All fields are little-endian IA-32 values with the same alignment as the V7/x86
port. Integer widths are shown for the on-disk layout.

### Superblock (`struct filsys`, 448 bytes)

| Field | Width | Meaning |
|---|---|---|
| `s_isize` | 16 | first data block / size of i-list in blocks |
| `s_fsize` | 32 | filesystem size in blocks |
| `s_nfree` | 16 | number of valid entries in `s_free` (0..50) |
| `s_free[50]` | 50 x 32 | cached free-block stack |
| `s_ninode` | 16 | number of valid entries in `s_inode` (0..100) |
| `s_inode[100]` | 100 x 16 | cached free inode numbers |
| `s_flock`, `s_ilock` | 8 each | in-core free-list/i-list locks while mounted |
| `s_fmod` | 8 | superblock modified flag |
| `s_ronly` | 8 | mounted read-only flag |
| `s_time` | 32 | last superblock update time |
| `s_tfree` | 32 | total free blocks ("not maintained by this version") |
| `s_tinode` | 16 | total free inodes ("not maintained by this version") |
| `s_m`, `s_n` | 16 each | interleave factors (unused here) |
| `s_fname[6]`, `s_fpack[6]` | 6 each | filesystem/pack names |

The V7 kernel does **not** maintain `s_tfree` or `s_tinode`; free-space
accounting is defined by the `s_free` chain and the inode allocation scan.
`getfs()` validates `s_nfree <= NICFREE` and `s_ninode <= NICINOD` when a
filesystem is first accessed, zeroing both counts if they are corrupt.

### Inode (`struct dinode`, 64 bytes)

| Field | Width | Meaning |
|---|---|---|
| `di_mode` | 16 | type (`IFMT`) and permission/mode bits |
| `di_nlink` | 16 | number of directory entries |
| `di_uid`, `di_gid` | 16 each | owner and group |
| `di_size` | 32 | size in bytes |
| `di_addr[40]` | 40 | 13 block addresses, 3 bytes each, packed |
| `di_atime`, `di_mtime`, `di_ctime` | 32 each | access, modify, change times |

The 40-byte address area holds 13 24-bit block numbers (`l3tol`/`ltol3`):
10 direct blocks, one single-indirect, one double-indirect, and one
triple-indirect block address. `bmap()` supports all four levels; block
addresses beyond the 13th level return `EFBIG`. For character/block devices,
the address area holds the device number (`i_rdev`).

### Indirect blocks

An indirect block contains 128 32-bit block numbers (`daddr_t`, 4 bytes each;
`NINDIR = 128`). Single, double, and triple indirection nest these arrays.

### Directory entries (`struct direct`, 16 bytes)

| Field | Width | Meaning |
|---|---|---|
| `d_ino` | 16 | inode number; 0 means a free slot |
| `d_name[14]` | 14 | name, NUL padded (`DIRSIZ = 14`) |

The root directory contains `.` and `..` pointing at the root inode. Each
subdirectory contains `.` pointing at itself and `..` pointing at its parent.
Names are limited to 14 bytes; longer path components are truncated to 14
bytes by `namei()` (historical V7 behaviour).

## Allocator

### Free-block list

`free()` in `os/kernel/sys/alloc.c` implements V7's FILO free stack:

- `s_free[0..s_nfree-1]` holds up to `NICFREE` (50) block numbers.
- Freeing pushes a block; when the stack reaches 50 entries, the 50 numbers
  are written into the block being freed (`struct fblk`: `df_nfree` plus
  `df_free[50]`) and `s_nfree` becomes 0 before the new block is pushed.
- The bottom of the list is terminated by a sentinel `0` (`s_nfree = 1`,
  `s_free[0] = 0` when the list is empty).
- `alloc()` pops a block. If `s_nfree` reaches 0, it reads the next chain block
  from the just-popped block. It rejects out-of-range blocks with `badblock`
  (`bn < s_isize || bn >= s_fsize`) and fresh blocks are zeroed before use.
- When the list is exhausted (`s_nfree <= 0` or popped `bno == 0`), `alloc()`
  prints `no space on dev x/y`, sets `s_nfree = 0`, and returns `NULL` with
  `u.u_error = ENOSPC`.

This is why deleting and re-creating files keeps free-space accounting
consistent: every data and indirect block freed by `itrunc()` goes back onto
the same chain.

### Inode allocation

`ialloc()` first pops candidates from `s_inode[0..s_ninode-1]`
(`NICINOD = 100`). It skips inodes that are not free or still present in the
in-core inode table. When the cache is empty, it scans the i-list blocks for
zero-mode inodes and refills the cache. When no inode is available it prints
`Out of inodes` and sets `ENOSPC`. `ifree()` returns up to `NICINOD` inode
numbers to the cache. `iput()` truncates the file and frees the inode when its
link count is zero and the last reference is dropped.

### Free-space accounting checks

The V7 tools and the host checker validate accounting by walking the free list
and the inode block pointers:

- `df /dev/hd0a` prints the number of blocks in the free list (it syncs first).
- `icheck /dev/hd0a` cross-checks the inode block lists and free list.
- `dcheck /dev/hd0a` checks directory entries and link counts.
- `v7fs_tool check <image> <a|e>` (added) walks every allocated inode and its
  direct/indirect blocks, validates directory entries, walks the free chain,
  rejects out-of-range/duplicate/overlapping blocks, and requires
  `used_blocks + free_blocks == s_fsize - s_isize`.

## Directory and path semantics

`namei()` in `os/kernel/sys/nami.c` resolves a pathname:

- A leading `/` starts at `u.u_rdir` (set by `chroot`) or the root inode;
  otherwise it starts at the current directory `u.u_cdir`.
- Each directory component must be a directory (`ENOTDIR`) and searchable
  (`IEXEC` checked by `access()`).
- A component is copied into `u.u_dbuf` up to `DIRSIZ` bytes; longer names are
  silently truncated.
- Lookup scans directory blocks from offset 0. Entries with `d_ino == 0` are
  empty slots; the first such slot is remembered so a subsequent create reuses
  it rather than growing the directory (`flag == 1`).
- Crossing into a mounted filesystem happens when `..` in the root inode of a
  mounted filesystem resolves to the mounted-on inode's parent through the
  mount table.
- `flag == 2` (delete) leaves the matched entry in `u.u_dent` and returns the
  parent directory, which `unlink()` then zeroes.
- If a component is not found for `flag == 1`, namei returns `NULL` with
  `u.u_pdir` set to the parent and `u.u_dbuf` holding the new name.

Directory entry removal sets `d_ino = 0`; directory sizes never shrink.

### mkdir, rmdir, and rename

V7 has no `mkdir`, `rmdir`, or `rename` system calls.

- `mkdir(1)` (historical `utils/mkdir.c`) creates the directory with
  `mknod(IFDIR)`, then calls `link(dir, dir/.)` and `link(parent, dir/..)`.
  Those links give the new directory link count 2 and increment the parent's
  link count.
- `rmdir(1)` (historical `utils/rmdir.c`) removes `name/..`, `name/.`, and
  `name`. ReUnix blocks explicit unlink of `.` and `..` (issue #54), so
  `unlink()` of an empty directory now completes the parent `..` link
  decrement and sets the directory link count to zero so `iput()` frees the
  inode and its block. This preserves the observable V7 `rmdir` result and
  keeps the dot-entry protection (see `HISTORICAL_CHANGES.md`). Non-root
  directory `unlink()` now returns `EPERM` instead of silently doing nothing.
- `mv(1)` implements renaming with `link()` + `unlink()` on the same
  filesystem. Across filesystems, `link()` returns `EXDEV` and `mv` falls back
  to copying the file and unlinking the source. Both paths are exercised by
  `tests/filesystem/run-qemu-fs-tests.sh`.

## Permissions, ownership, and hard links

Mode bits live in `di_mode`: `IFMT` file type (`IFREG`, `IFDIR`, `IFCHR`,
`IFBLK`, plus MPX types), 9 permission bits, `ISUID`, `ISGID`, and `ISVTX`.
`access()` checks read/write/execute against the inode owner/group and the
current `u.u_uid`/`u.u_gid`; root bypasses permission checks.

- `umask()` masks creation modes in `maknode()`.
- `creat()` on an existing file truncates it without changing its mode.
- `open()` of a directory for writing returns `EISDIR`.
- `chmod()` is restricted to the owner or root; `chown()` is root-only.
  ReUnix additionally refuses `chmod`/`chown` on protected system inodes.
- File creation records `u_uid`/`u_gid` from the process.

Hard links use `di_nlink`:

- `link()` increments the link count after writing the new directory entry.
  It returns `EEXIST` if the target exists and `EXDEV` if the new link would
  be on another filesystem. Only the owner or root may add links, and ReUnix
  protects critical system inodes.
- `unlink()` decrements the link count after clearing the directory entry.
  The inode and its blocks are freed on the last `iput()` when the count
  reaches zero, so an already-open file remains readable until its last file
  descriptor is closed.
- Directory links are permitted only for root (needed by `mkdir`); ReUnix now
  returns `EPERM` to non-root callers instead of silently succeeding.

## Mount and unmount

`struct mount mount[NMOUNT]` (`NMOUNT = 8`) holds the mount table. `mount(2)`
is root-only in ReUnix (`suser()`). It:

1. opens the block device and reads its superblock (`SUPERB` = block 1);
2. copies the superblock into an in-core buffer (`m_bufp`);
3. sets `s_ronly` from the read-only flag, and clears `s_ilock`/`s_flock`;
4. marks the mounted-on inode `IMOUNT`; `iget()` follows the mount table to
   translate inode lookups on the mounted-on inode to the mounted root.

`umount(2)` (root-only) calls `xumount()` and `update()`, refuses with `EBUSY`
if any in-core inode still references the device, closes the device, clears
`IMOUNT`, and drops the superblock buffer. Remounting a filesystem after
unmount is covered by the QEMU tests (`/etc/umount /dev/hd0e`, then
`/etc/mount /dev/hd0e /usr`).

The default image mounts `/usr` (`/dev/hd0e`) at boot in `/etc/rc` and `/.profile`.

## Reads, writes, buffer cache, and write ordering

`readi()`/`writei()` in `rdwri.c` operate through the V7 buffer cache
(`bio.c`: `bread`, `breada`, `getblk`, `bdwrite`, `bwrite`, `bflush`). Key
properties:

- Writes of full 512-byte blocks use `getblk()`; partial blocks read the block
  first (`bread()`) and modify it in place.
- Writes are deferred in the buffer cache (`bdwrite`); `sync()` invokes
  `update()`, which writes dirty inodes, writes modified superblocks, and
  flushes the buffer cache (`bflush(NODEV)`).
- There is no per-file `fsync`; `sync(2)`/`update()` is the durability point.
- Sparse writes (`lseek` past EOF then `write`) allocate only the written
  blocks; reading a hole returns zero bytes (`bmap(..., B_READ)` returns -1
  and `readi()` substitutes a zeroed buffer).
- `writei()` extends `i_size` as it writes and stops on the first error
  (`ENOSPC` from `alloc` or `EIO` from a device error). Bytes accepted before
  the error remain in the file.

## Disk-full behaviour

When the free list is exhausted, `alloc()` reports `no space on dev x/y` on the
console and returns `ENOSPC`. `bmap()` propagates failure, `writei()` stops,
and the `write(2)` call returns `-1` with `errno = ENOSPC`; the file retains
the bytes written before the failure and its size reflects them.

Verified in QEMU (`fs_probe fill` on the 10000-block root filesystem):

```text
no space on dev 0/56
FSPROBE_FILL_WRITTEN=2404352 FSPROBE_FILL_ERRNO=28
FSPROBE_FILL_SIZE=2404352
PASS disk full reports ENOSPC
PASS partial file readable
PASS unlink fill
PASS space reusable after disk full
```

`df /dev/hd0a` before and after unlinking the filled file returned the same
free-block count (4734 in the verified run), and the next created file read
back correctly.

## Consistency rules and recovery

### Invariants

A consistent filesystem satisfies:

- Every block in `[s_isize, s_fsize)` is either reachable from an allocated
  inode (data or indirect) or present once in the free list, never both, never
  duplicated.
- Every directory entry references a valid allocated inode.
- Directory link counts match their `.`/`..` and parent/child references
  (checked by `fsck`/`dcheck`).
- Inode block pointers are in range.

### Tools

| Tool | Where | Role |
|---|---|---|
| `icheck /dev/hd0a` | V7 `/bin/icheck` | Walk inode blocks and free list; reports used/free/missing |
| `dcheck /dev/hd0a` | V7 `/bin/dcheck` | Check directory entries and link counts |
| `fsck /dev/hd0e` | V7 `/etc/fsck` | Five-phase V7 checker/repair; `-y` answers yes |
| `df /dev/hd0a` | V7 `/bin/df` | Count blocks on the free list |
| `v7fs_tool check <img> <a|e>` | ReUnix host tool | Structural check of inodes, blocks, directories, free list |

`v7fs_tool check` on the pristine boot image:

```text
check build-x86/reunix-0.0.4-x86.img a: files=247 used_blocks=4967 free_blocks=4780 errors=0
check build-x86/reunix-0.0.4-x86.img e: files=2069 used_blocks=20785 free_blocks=227962 errors=0
```

### Data corruption

V7 has no data-block checksums. Overwriting one data block of
`/usr/tmp/target` on the host and rebooting produced altered file contents with
no error, while `icheck` still reported `missing 0` and `dcheck` remained
clean:

```text
PASS corrupted data is returned without checksum error
PASS structural check unaffected by data corruption
PASS dcheck clean after data corruption
```

### Device errors / truncated image

Truncating the image file so a `/usr` file block lies beyond EOF makes the ATA
driver fail the transfer; the read returns an I/O error (`EIO`) instead of
stale data. Verified:

```text
PASS truncated image read reports EIO
```

### Interrupted writes

There is no journaling. Writes are deferred in the buffer cache and only
`update()`/`sync()` writes the superblock, inodes, and buffered data in a
single pass. Killing QEMU while a 400-block file is being written to
`/usr/tmp` (without `sync`) leaves the on-disk free list and inode state
inconsistent: some evicted inode/data blocks are on disk while the superblock
still describes the old free list. On reboot the filesystem mounts and the
root filesystem remains usable, but `/usr` fails the V7 checkers:

```text
Bad free list, entry count of block 48122 = -23131
files   2073 (r=1937,d=136,b=0,c=0)
used   20807 (i=463,ii=18,iii=0,d=20308)
free       8
missing227950
```

Recovery is the historical V7 procedure: run `/etc/fsck -y /dev/hd0e` before
mounting `/usr`. In the verified run fsck removed the partial file, fixed the
inode count, salvaged the free list, and reported:

```text
** Phase 4 - Check Reference Counts
FREE INODE COUNT WRONG IN SUPERBLK
FIX?  yes

** Phase 5 - Check Free List
BAD FREEBLK COUNT
BAD FREE LIST
SALVAGE?  yes

** Phase 6 - Salvage Free List
2073 files 20789 blocks 227958 free

***** FILE SYSTEM WAS MODIFIED *****
```

After repair, `icheck` reported `missing 0`, `dcheck` was clean, and the
previously synced `/usr` file was still readable. Data written and synced
before the crash is present; data only held in the buffer cache may be lost,
and metadata must be repaired with `fsck`.

## Host tool: `src/tools/v7fs_tool.c`

The host tool manipulates V7 filesystems inside the MBR image:

```text
v7fs_tool ls    <image> <a|e> <dir>
v7fs_tool cat   <image> <a|e> <path>
v7fs_tool put   <image> <a|e> <host-file> <v7-path> <octal-mode>
v7fs_tool mknod <image> <a|e> <v7-path> <octal-mode> <major> <minor>
v7fs_tool check <image> <a|e>
```

Audit findings fixed in this workstream:

1. `free_block()` rejected a block equal to `s_isize` (off-by-one against the
   kernel's `badblock`, which accepts `bn == s_isize`). It now frees blocks in
   `[s_isize, s_fsize)`.
2. `free_block()` did not restore the `0` sentinel when the free stack was
   empty, so freeing into a drained list could later cause `alloc_block()` to
   read garbage as a chain count. It now writes the sentinel exactly like the
   kernel's `free()`.
3. `alloc_block()` validated the popped block range and now validates the
   `df_nfree` count loaded from a chain block.
4. Added `check` described above.

`cmd_put()` handles direct, single-indirect, and double-indirect files; files
larger than double-indirect capacity are rejected with a diagnostic.
`tests/tools/test_v7fs_tool.c` covers a 296-block file (151,552 bytes) that
uses both indirect levels and drains the whole free list, overwrites it with a
small file to verify reclamation (including the `s_isize` boundary block), and
checks that `check` detects a corrupted superblock count. The existing 64-block
synthetic image test still passes.

## Tests

- `tests/filesystem/run-qemu-fs-tests.sh`: scripted QEMU suite (five boots on
  temporary image copies; session logs under `build-x86/fs-tests/`). Covers
  file I/O, append/seek, truncation, open-fd lifetime, hard links, cross-device
  links, permissions, large and sparse files, directory creation/removal and
  reclamation, `mv` within and across filesystems, `chmod`, mount/umount,
  disk-full and recovery, free-space accounting cycles (including an 8-file x
  20-block cycle: `free_before=4734 free_after=4566 delta=168 expected=168`),
  reboot persistence on both partitions, data corruption, image truncation,
  interrupted write followed by `fsck -y`, and host `v7fs_tool check`.
- `tests/filesystem/fs_probe.c`: guest C11 probe built against the V7 libc
  (syscalls in `os/user/include/v7_sys.h`).
- `tests/tools/test_v7fs_tool.c` (`tool-v7fs` CTest): host tool round trips,
  large/double-indirect file, free-list reclamation, and checker corruption
  detection.

Verified commands on the device host (macOS arm64, QEMU 11.2.0):

```sh
cmake -S . -B build && cmake --build build --parallel
ctest --test-dir build --output-on-failure
# 100% tests passed out of 34

export REUNIX_MATERIALS=/path/to/reunix-materials
./tools/build-reunix-image.sh
./tests/filesystem/run-qemu-fs-tests.sh
# FS TESTS PASSED (logs: .../build-x86/fs-tests)

sh tests/kernel/run-qemu-security-tests.sh
# PASS kernel-security-guard
```

## Limitations

- No journaling, logging, or write-ahead ordering; an unclean shutdown can
  leave the free list or link counts inconsistent and requires `fsck`.
- No data or metadata checksums; block corruption is returned to readers.
- No `fsync`; only `sync()`/`update()` provides a durability point.
- No `rename` or `mkdir`/`rmdir` system calls; historical userland commands
  implement them with `link`/`unlink`/`mknod`.
- Filenames are silently truncated to 14 bytes.
- `s_tfree` and `s_tinode` in the superblock are not maintained by the V7
  kernel; use `df`/`icheck` or `v7fs_tool check` for accounting.
- If creating a new file fails after `maknode()` allocated an inode (for
  example, the parent directory cannot grow because the disk is full), the V7
  code can leave an allocated inode unreferenced. This is the historical
  behaviour; `fsck` reclaims such inodes.
- The host `put` command does not implement triple-indirect files and the
  host `free_inode_blocks()` does not walk a triple-indirect address; the
  kernel `bmap()` supports triple indirection, but only direct, single, and
  double indirect files were exercised by the tests.
- Host `add_dir_entry()` only grows directories using direct blocks (up to 10
  blocks / 320 entries).
- A filesystem mounted read-only (`s_ronly`) is not re-tested here beyond the
  write-suppression check in `iupdat()`/`update()`.
