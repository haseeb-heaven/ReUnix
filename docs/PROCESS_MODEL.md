# ReUnix Process Model

Audit scope: the Research Unix V7 process implementation carried in
`os/kernel/sys/{sys1,sysent,trap,slp,text,sig,clock,fio}.c` plus the IA-32
machine-dependent context switch in `os/kernel/conf/mch.S` and the process
selector in `os/kernel/sys/machdep.c`. The historical V7 sources under
`kernel/` remain untouched; every behavioural change found by this audit is in
`HISTORICAL_CHANGES.md`.

Verified on IA-32 (`qemu-system-i386`, 32 MiB guest RAM) by
`tests/process/run-qemu-process-tests.sh`. The suite runs one guest per case,
boots the ReUnix image, executes the test binary through `/.profile`, and
requires the case marker in the serial log.

## Data structures

### Process table

`struct proc` (`os/kernel/h/proc.h`) is the swappable part of a process.
`struct proc proc[NPROC]` is statically allocated in `os/kernel/conf/c.c`
(`NPROC = 150`). Fields:

| Field | Meaning |
|---|---|
| `p_stat` | state code (see below), `0`/`NULL` means a free slot |
| `p_flag` | `SLOAD` (01), `SSYS` (02), `SLOCK` (04), `SSWAP` (010), `STRC` (020), `SWTED` (040), `SULOCK` (0100) |
| `p_pri` | scheduling priority, lower values win (negative is high priority) |
| `p_time`, `p_cpu`, `p_nice` | residency age, decaying CPU usage and nice value used by the scheduler |
| `p_sig` | 16-bit pending-signal bitmask (`NSIG = 17`, signals 1..16) |
| `p_uid`, `p_pgrp` | effective uid and process-group id used for TTY signal delivery |
| `p_pid`, `p_ppid` | unique pid and parent pid (`short`) |
| `p_addr`, `p_size` | first core page (click) and size in 4 KiB pages of the in-core/swap image |
| `p_wchan` | event address currently slept on |
| `p_textp` | shared pure-text segment (`struct text`) or `NULL` |
| `p_link` | link used by the run queue and sleep-queue hash buckets |
| `p_clktim` | alarm countdown in clock ticks |
| `p_utime`, `p_stime`, `p_comm` | per-process accounting counters and command name |

`struct xproc` overlays the same slot and holds the fields a parent needs in
`SZOMB` state: `xp_xstat` (wait status), `xp_utime` and `xp_stime`.

PIDs are allocated in `newproc()` from the global `mpid` counter, incremented
per fork and wrapped at 30000; a candidate is rejected if it collides with a
live `p_pid` or `p_pgrp`.

### USER area and per-process kernel stack

`struct user` (`os/kernel/h/user.h`) is the non-swappable per-process control
block. It carries the saved context labels (`u_rsav`, `u_qsav`, `u_ssav`),
user-mode register pointer `u_ar0`, syscall arguments/results, open file table
`u_ofile[NOFILE]`/`u_pofile[NOFILE]`, current/root directory inodes, signal
dispositions `u_signal[NSIG]`, user/system/children CPU times, text/data/stack
sizes, `u_utab[4]` for the current address-space layout, and `u_mmaps[8]` for
mmap regions.

The process image is `USIZE + u_dsize + u_ssize` pages: the first `USIZE` (2)
pages hold the USER block and the kernel stack, followed by data and stack.
Each process therefore owns a private kernel stack. On this IA-32 port the
USER block and kernel stack are mapped at fixed kernel virtual addresses via
the `kptu`/`kptk` page-table entries in `mch.S`; `resume()` repoints those
entries at the target process's `p_addr` pages before restoring registers, so
C code referencing `u` always sees the running process's block.

### Text segments

`struct text text[NTEXT]` (`NTEXT = 40`) implements V7 shared pure text for
`0410` a.out images. V7/x86's a.out handling folds `0407` images into data;
the native ELF32 loader does not share code pages and sets `u_tsize = 0`.
`text.c` still implements swap-in/swap-out (`xswap`, `xswap`/`xalloc`/`xfree`)
for legacy 0410 images.

### File table

`struct file file[NFILE]` (`NFILE = 175`) is shared by all processes. Each
`open`/`creat`/`dup`/`pipe` consumes a descriptor slot in `u_ofile` and
references a `struct file`. `f_count` is the number of processes/descriptors
referencing that file structure; it is incremented on `fork` for every inherited
descriptor and decremented in `closef()`.

## Process states

`p_stat` codes in `os/kernel/h/proc.h`:

| Code | Name | Meaning |
|---|---|---|
| 1 | `SSLEEP` | sleeping on `p_wchan` |
| 2 | `SWAIT` | abandoned state (not used by the current scheduler path) |
| 3 | `SRUN` | runnable, on the run queue when `SLOAD` is set |
| 4 | `SIDL` | intermediate during `fork`/swap-out |
| 5 | `SZOMB` | zombie: exited, waiting for the parent to `wait` |
| 6 | `SSTOP` | traced process stopped by `ptrace` |
| 0 | `NULL` | free slot |

Transitions:

- `newproc()` allocates a free slot and marks it `SRUN`.
- `sleep()` enters `SSLEEP`, links the process into the sleep hash queue
  (`slpque[64]`), and calls `swtch()`.
- `wakeup()` removes sleepers on the matching channel and calls `setrun()`,
  which makes them `SRUN` and appends them to `runq`.
- `exit()` frees the process image and marks the slot `SZOMB`; `wait()` in the
  parent clears the slot (`p_stat = NULL`).
- `stop()` / `ptrace` enter and leave `SSTOP`.

## Scheduling and context switch

The scheduler is a V7 priority scheduler with two levels:

1. **Swapper (process 0).** `proc[0]` runs the `sched()` loop from
   `main()`. When processes are swapped out it chooses the one that has waited
   longest (weighted by nice), allocates core with `malloc(coremap, ...)`, and
   swaps it in; if core is short it picks sleeping low-priority or old
   processes to swap out. In practice the static core cap and small process
   images mean most processes stay resident.
2. **Run queue.** `swtch()` saves the current process's kernel context into
   `u_rsav`, resumes process 0, and lets the scheduler scan `runq` for the
   lowest `p_pri` among `SRUN && SLOAD` processes. With no runnable process it
   calls `idle()` (`sti; hlt`).

Priorities are clamped around the V7 constants in `param.h`:
`PSWP=0`, `PINOD=10`, `PRIBIO=20`, `PZERO=25`, `PWAIT=30`, `PSLEP=40`,
`PUSER=50`, `NZERO=20`. Sleeping at `pri > PZERO` is interruptible by
signals; `pri <= PZERO` is not. `setpri()` recomputes the running priority
from `(p_cpu & 0377)/16 + PUSER + p_nice - NZERO`, and `clock()` decays
`p_cpu` once per second and notes runnable work (`runrun`). The clock interrupt
(`HZ = 60`) also updates user/system times, decrements alarms, wakes `lbolt`,
and nudges `runrun` every second.

`trap()` returns to user mode in `os/kernel/sys/trap.c` and, if `runrun` is
set, calls `qswtch()`, which puts the current process back on `runq` and calls
`swtch()`. The machine switch itself is `save()`/`resume()` in
`os/kernel/conf/mch.S`: `save()` stores `ebx/esp/ebp/esi/edi/eip` in a
`label_t`; `resume()` switches the per-process USER/kernel-stack mappings,
reloads `cr3` (`mov %cr3`), restores the saved registers, and returns with
`eax = 1` at the saved EIP.

## fork

`fork()` (`sys1.c`) first verifies that a full `MAXMEM` image's worth of swap
could exist, then scans `proc[]` for a free slot and enforces:

- `p2 == NULL` → `EAGAIN` (no free slot);
- non-root: only one slot left or more than `MAXUPRC` (25) live processes of
  the same uid → `EAGAIN`.

`newproc()` allocates the new process-id and the new `struct proc` copy of the
parent's uid, process group, nice value, text pointer and command name. It
increments reference counts for inherited open files, current/root directory
inodes and shared text. The complete process image (USER block, kernel stack,
data and stack) is copied page-by-page with `copyseg()`; if core is full, the
parent is swapped out to produce the child image

The child resumes in `newproc()` with the syscall return value set to the
parent's pid; the `fork()` wrapper (`os/user/v7_syscalls.S`) returns 0 in the
child and the child pid in the parent (the kernel skips the 2-byte branch in
the parent by advancing EIP over the wrapper's `jmp`). `fork()` also duplicates
mmap regions through `mmap_fork_dup()` (shared segments bump a refcount,
private segments copy pages).

## exec

`exec()` and `exece()` (`sys1.c`) load an executable in place:

1. Resolve the pathname and check execute permission.
2. Copy argument/environment strings into swap space up to `NCARGS = 5120`.
3. Read the first 32-bit magic:
   - `0407` (plain a.out / 0407 V7/x86) and `0410` (read-only shared text)
     go through the V7 `getxfile()` path (text/data/stack layout, optional
     text segment through `xalloc`).
   - ELF32 magic `0x464c457f` with `ET_EXEC`, `EM_386`, little-endian and at
     most 16 program headers goes through `load_elf32()`. It validates
     `PT_LOAD` ranges (`p_filesz <= p_memsz`), maps `max_end` pages, loads
     file contents, and requires the entry point inside a `PT_LOAD` segment.
   - `PT_INTERP` loads the named interpreter (the image provides
     `/usr/lib/ld.so.1`) into the reserved `0x00400000` slot (`K_RTLD_ADDR`),
     writes a `struct k_rtld_info` magic/entry/phdr table at `0x00400000`, and
     starts the interpreter; the interpreter jumps to the executable entry.
   - Anything else → `ENOEXEC`.
4. Release the old mmap regions, text segment and image, install the new
   image, set SUID/SGID if not traced, write argv/envp pointers and strings to
   the new user stack, and reset registers in `setregs()`.
5. `setregs()` resets caught signal dispositions to default while preserving
   `SIG_IGN` (value `1`), clears general registers and sets EIP to the entry
   point. Descriptors marked `EXCLOSE` are closed; other descriptors survive
   `exec`. `u_comm`/`p_comm` are updated for accounting.

`exec` leaves the pid and parent pid unchanged. A failed `exec` returns `-1`
with the V7 error (`ENOENT`, `EACCES`, `ENOEXEC`, `E2BIG`, `EFAULT`, `ENOMEM`).

## wait and exit

`exit(rv)` (`sys1.c`):

- clears tracing/lock flags and the alarm;
- sets all signal dispositions to ignore (`1`) for the dying process;
- closes every open descriptor through `closef()`, which decrements
  `f_count` and only invokes the device `d_close` on the last reference;
- releases the current and root directory inodes, mmap regions
  (`mmap_free_all()`), text segment (`xfree()`), accounting record and core
  pages;
- sets `p_stat = SZOMB`; stores the wait status in `xp_xstat` (exit status in
  bits 8..15, signal number in bits 0..6, core-dump bit `0200` when
  applicable) and accumulated child times in `xp_utime`/`xp_stime`;
- reparents any children to init (`proc[1]`), wakes them if stopped, wakes the
  parent on `&proc[parent]`, and switches away.

`rexit()` masks the caller's status to 8 bits and shifts it left by 8, so
`exit(300)` is observed by `wait` as status `44 << 8`. Signal death stores the
signal number directly (observed as `WTERMSIG` in the low byte).

`wait()` scans `proc[]` for children (`p_ppid == current pid`):

- a `SZOMB` child is reaped: the slot is cleared (pid/ppid/pgrp/signal/flags/
  wchan/state), its pid and status are returned, and its times are added to
  `u_cutime`/`u_cstime`;
- an `SSTOP` traced child reports `(fsig(p) << 8) | 0177` once;
- if children exist but none are ready, the caller sleeps on
  `u.u_procp` at `PWAIT`;
- with no children it fails `ECHILD`.

An orphaned child is reparented to `proc[1]`; init reaps its zombies.

## Signals

The V7 signal set is `NSIG = 17` (signals 1..16): `SIGHUP`, `SIGINT`,
`SIGQUIT`, `SIGINS`, `SIGTRC`, `SIGIOT`, `SIGEMT`, `SIGFPT`, `SIGKIL`,
`SIGBUS`, `SIGSEG`, `SIGSYS`, `SIGPIPE`, `SIGCLK`, `SIGTRM`.

- `ssig()` (syscall 48) rejects relative numbers outside 1..15 and `SIGKIL`
  with `EINVAL`; it clears a pending instance of the signal and returns the old
  disposition.
- Disposition encoding: `0` = default, `1` = ignore, otherwise the user-mode
  handler address.
- `kill()` (syscall 37) walks the process table. `pid == 0` targets the
  caller's process group; `pid == -1` as root targets all user processes;
  kernel processes (`proc[0]`, `proc[1]`, `SSYS`), zombies and `SIDL` slots
  are never signalled. Permission requires root or matching uid. A missing
  target returns `ESRCH` (invalid PIDs are also rejected in `setprio()` the
  same way).
- `psignal()` sets the pending bit, elevates priority to `PUSER`, and wakes an
  interruptible sleeper (`SSLEEP`, `p_pri > PZERO`) through `setrun()`.
- `issig()` returns the first deliverable signal, discarding ignored ones.
  `psig()` implements default actions (terminate, with optional `core` file
  for quit/illegal-instruction/trace/IOT/EMT/FP/bus/segment/syscall), resets
  one-shot handlers to default after delivery (except `SIGINS` and `SIGTRC`),
  or calls `sendsig()`.
- `sendsig()` (`machdep.c`) simulates a call: it pushes the interrupted EIP on
  the user stack (growing the stack if necessary) and sets EIP to the handler.
  Handlers return normally with `ret`. There is no signal-number argument, no
  signal mask save/restore, and no automatic syscall restart: a blocking
  syscall interrupted by a signal returns `EINTR`.
- `alarm(seconds)` stores a countdown in `p_clktim`; the clock delivers
  `SIGCLK` when it reaches zero. TTY input can signal a whole process group
  through `signal(pgrp, sig)`.

`SIGKIL` cannot be caught or ignored and takes the default termination path.

## Limits and exhaustible resources

| Limit | Value | Source |
|---|---|---|
| Process slots | 150 (`NPROC`) | `os/kernel/h/param.h` |
| Processes per non-root uid | 25 (`MAXUPRC`) | `param.h` |
| Open descriptors per process | 20 (`NOFILE`) | `param.h` |
| System-wide open file structures | 175 (`NFILE`) | `param.h` |
| Exec argument+environment bytes | 5120 (`NCARGS`) | `param.h` |
| Signals | 17 (`NSIG`), 1..16 usable | `param.h` |
| Shared text segments | 40 (`NTEXT`) | `param.h` |
| Maximum core image | `MAXMEM` = 48*64 KiB (12 MiB cap on usable core pages) | `param.h` |
| Initial/stack growth increments | 1 page / 1 page (`SSIZE`, `SINCR`) | `param.h` |
| Timer | 60 Hz (`HZ`), one-second scheduler/lightning tick | `param.h` |
| Callouts | 20 (`NCALL`) | `param.h` |

Observed behaviour: a root process can create 147 concurrent children before
`fork` fails with `EAGAIN` (the last table slot is reserved); a non-root
process receives `EAGAIN` after 25 children (`MAXUPRC`). Slots are reusable
immediately after `wait`, and a full-table burst no longer breaks the parent's
inherited descriptors.

## Defects found and fixed by this audit

1. **Caught handler surviving exec when its address is odd**
   (`os/kernel/sys/sys1.c:setregs`). V7's `(*rp & 1) == 0` ignore test
   misclassified any handler whose code was placed at an odd address (Clang
   `-Os` emitted `caught_handler` at `0x204b`). After `exec`, a signal then
   jumped to the old image's address and faulted (`** SIGNAL 11 **`) instead of
   defaulting. Fixed to reset every disposition except the exact `SIG_IGN`
   value `1`. Regression: `tests/process/process_exec.c` installs an odd-address
   handler, execs a helper, and verifies SIGTERM termination status 15.
2. **Open-file reference count overflow at 127 shared descriptors**
   (`os/kernel/h/file.h:struct file`). `char f_count` wrapped after 127
   children inherited the parent's stdin/stdout/stderr, so the first child exit
   closed the shared console file structures and the parent's later output
   vanished. Widened to `short` (same IA-32 layout); `tests/process/process_table.c`
   verifies the parent's stdout still works after filling the table.

## Not implemented / known limits

- **Single processor only**: no SMP, no per-CPU state, no spinlocks beyond
  `spl0..spl7`, and `mch.S` manipulates global page tables.
- **No kernel threads or modern threads**: the kernel has only V7 processes.
  `os/user/v7_pthread.c` is a userland library layered over processes/syscalls;
  it is not a scheduler thread abstraction.
- **No process groups/sessions in the POSIX sense**: syscall 39 (`setpgrp`) is
  `nullsys`; `p_pgrp` is inherited and only used for TTY group signalling.
- **No `waitpid` options, job control, or `SIGCHLD`**: only `wait()` exists.
- **No copy-on-write fork, demand paging, or `vfork`/`clone`**: fork copies
  pages; only stack growth is demand-driven on page fault.
- **No rlimits, no `/proc`, no cgroups/naming**: process visibility is limited
  to the V7 `ps` model; the current `ps(1)` reads a snapshot through the
  driver-owned `/dev/fb0` `REUNIX_FB_IOCTL_GET_PROCS` ioctl (capped at 32
  entries).
- **No modern signal API**: no `sigaction`, signal masks, `SA_RESTART`,
  real-time signals, or signal-number argument; signals are one-shot for
  caught handlers.
- **No scripts or `#!` interpreters**: unknown magic returns `ENOEXEC`.
- **No ptrace completeness beyond V7**: `ptrace`/`procxmt` exist, including
  stop state and single-step (`SSTOP`), but there is no modern debug API.
- **No swap tuning or per-process accounting limits**: V7 swap map is fixed
  (`SMAPSIZ` 50 entries, 32000 blocks) and the core cap `MAXMEM` bounds total
  user memory.

## Verification suite

`tests/process/run-qemu-process-tests.sh [case ...]` builds the test binaries
with the V7 runtime objects, installs them into copies of the boot image,
boots QEMU with the test as the single-user profile command, and asserts a
marker in the serial log. Cases:

| Case | Binary | Coverage |
|---|---|---|
| `fork_wait` | `pfork` | fork/exit/wait statuses, ECHILD, parent/child identity, PID uniqueness, multi-child reaping |
| `pipe_ipc` | `pipipc` | blocking/wakeup ping-pong, 4 concurrent writers on one pipe |
| `signals` | `psig` | handler delivery and return, one-shot reset, default termination, SIGKILL, ignore, alarm, EINTR, invalid signal/PID |
| `exec` | `pexec` | a.out `0407`, ELF32 `ET_EXEC`, `PT_INTERP`, argv/envp layout, ENOENT/EACCES/ENOEXEC, handler reset, fd inheritance |
| `resources` | `presrc` | file-table, mmap/VA and pty cleanup on exit/exec, pipe EOF, zombie visibility and reap, slot reuse |
| `table` | `ptable` | NPROC exhaustion (147 children), EAGAIN, MAXUPRC=25, slot recovery, orphan reparenting to init, shared-file survival |
| `stack` | `pstack` | user stack growth, concurrent recursion, 8-process syscall/context-switch isolation |

Observed result on the fixed kernel (`PROCESS_TEST_MEM=32M`): all seven cases
print `PASS process-<case>`; each QEMU run is a reproducible check of the
corresponding kernel path.
