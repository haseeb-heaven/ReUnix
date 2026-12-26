# Workstream 3 — Real upstream MATE: baseline decision and dependency-chain progress

- **Date:** 2026-12-26
- **Thread:** REUN-51 (W3)
- **Repo state:** `develop` at `1746379` (baseline audit PR #110) → branch `feature/w3-mate-upstream-deps`
- **Status:** first real upstream libraries built and run on the AT&T Research Unix V7
  track; the MATE session itself is **not** reached. Nothing here marks W3 COMPLETE.

## 1. Baseline decision: target the Research Unix V7 track

The brief asked for a measured decision between the two AT&T Unix tracks. The evidence
in `docs/DESKTOP_COMPLETENESS_AUDIT.md` (§13, §5) and `docs/C_DESKTOP_EVALUATION.md` rules
out the System V / UnixWare 1.0 track for any MATE-era component:

| Constraint (measured, cited) | UnixWare 1.0 (SVR4.2) track | Research Unix V7 track (ReUnix) |
| --- | --- | --- |
| Compiler | gcc 2.95.3, C89 subset only (`docs/C_DESKTOP_EVALUATION.md` §2) — GLib 2.74/GTK 3 need C99 | clang 23 cross-compiles C11/C99 for `i386-unknown-none-elf` |
| Memory | hard 64 MiB physical cap, no swap (`docs/KDE_CEILING.md`) | QEMU guest boots with 1024 MiB (`mem = 1042564 KiB` in serial log) |
| X11 | X11R5 only: no Xft/XRender/Xrandr/Xfixes | own server over `/dev/fb0` (`os/user/cmd_xorg.c`), extensible in C11 |
| libc / libs | no pthreads, no dlopen, no iconv, no snprintf | extensible C11 libc + sysroot (`os/user/*`, rebuilt by `tools/build-trueunix-sysroot.sh`) |
| MATE attempt | glib 2.6.6 configure stops at iconv, then GTK 2 stops at X11R6 | real upstream zlib 1.3.1 and GLib 2.74.7 now build and (zlib, GLib core) run in the guest |

**Decision:** W3 targets the **Research Unix V7 track** (AT&T V7 kernel + ReUnix C11 userland/X
server). The System V track stays at KDE 1.1.2 / Xfce 3.8 and is not a MATE target. This
follows the audit's own P1 item 8 ("The SysV track stays at KDE 1.1.2 / Xfce 3.8 ... do not
attempt MATE there").

## 2. What was built and what was verified

| Step | Upstream source (pinned, SHA-256 verified) | Result | Guest verification |
| --- | --- | --- | --- |
| sysroot/libc | ReUnix C11 libc additions (iconv, libm, POSIX extras, libgcc helpers, headers) | built by `tools/build-trueunix-sysroot.sh` | used by both probes |
| zlib | `zlib-1.3.1.tar.gz` `9a93b2b7…` | 15/15 objects → `build-x86/w3/usr/lib/libz.a` | **PASS** `w3-zlib-upstream`: guest printed `REUNIX_W3_ZLIB zlib=1.3.1 raw=243 compressed=177 crc32=c9b1375a` / `REUNIX_W3_ZLIB_OK` |
| libffi | `libffi-3.4.6.tar.gz` `b0dea9df…` | autotools cross build (`--host=i386-unknown-elf`, `-fPIC`) → `libffi.a` + `ffi.h` | compiled and linked into the GLib probe; no standalone guest probe |
| GLib / GObject | `glib-2.74.7.tar.xz` `196ab86c…` (bundled pcre2 10.40 + proxy-libintl subprojects) | `libglib-2.0.a`, `libgobject-2.0.a` built; GIO 6 of its files still fail | **PASS** `w3-glib-upstream`: guest printed `REUNIX_W3_GLIB glib=2.74.7 lookup=v7` / `REUNIX_W3_GLIB_OK` |
| GLib GObject runtime | upstream GObject type system | links; `g_object_new(G_TYPE_OBJECT)` **hangs/recurses** in the guest: `GLib-CRITICAL (recursed) **: g_hash_table_lookup: assertion 'hash_table != NULL' failed` | **FAIL (open)** — likely the `GPrivate`/thread-local emulation in `os/user/v7_pthread.c`; not diagnosed further |

Reproduce:

```sh
tools/w3/fetch-sources.sh
tools/w3/build-deps.sh zlib
tools/w3/build-deps.sh libffi
tools/w3/build-deps.sh glib            # builds glib + gobject archives
REUNIX_W3_IMAGE=<v7.img> tests/w3/run-qemu-w3-zlib-test.sh
REUNIX_W3_IMAGE=<v7.img> tests/w3/run-qemu-w3-glib-test.sh
```

The QEMU runs above were executed against the audit's release image
(`~/.capy/work/reun47/v7.img`, v0.1.0-v7) with the probe injected at `/usr/bin` by
`build/v7fs_tool`.

## 3. Compiler/sysroot facts measured while doing this

- The cross driver is `tools/w3/i386-reunix-cc`: clang `-target i386-unknown-none-elf -m32
  -march=i486` (i486 minimum only because lock-free atomics require `cmpxchg`; the guest
  CPU is Pentium-class QEMU, still IA-32), freestanding, linked by `ld.lld` with
  `os/user/linker.ld`.
- GLib's own `config.h` requires lock-free atomics (`__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4`),
  `iconv`, `frexp`/`frexpl`, `posix_memalign`, `sys/poll.h`, `fnmatch`, `inttypes.h`,
  `sys/uio.h`, `net/if.h`, `arpa/nameser.h`, `resolv.h`, `mntent.h`, `pwd.h`, `utime.h`,
  and a real `<pthread.h>` type surface. Each was a genuine missing piece of the ReUnix
  C11 libc/headers and was implemented in C11 under `os/user/` (no shims in upstream code).
- GIO's remaining 6 failing files fail on upstream OS-conditional code
  (`gunixmounts.c`: `No _g_get_unix_mounts() implementation for system`, DNS macros in
  `gthreadedresolver.c`, `statfs` fields in `glocalfileinfo.c`). GLib only ships
  `#ifdef` branches for Linux/BSD/Solaris/macOS/Windows; a new OS needs carried patches.
  That is the next concrete step for GIO, not a platform impossibility.
- GIO/GLib were built `-Ddefault_library=static -Dtests=false -Dnls=disabled
  -Dlibmount=disabled -Dselinux=disabled -Dxattr=false`; the host-side `gdbus-codegen`
  needed a host `distutils.version` shim because Homebrew's Python is 3.14.

## 4. What is still missing for an actual MATE session

In dependency order, none of these have started beyond the rows above:

1. **GIO** (6 OS-conditional files need carried upstream patches, then `libgio-2.0.a`).
2. **GTK 3 stack**: FreeType, Fontconfig, HarfBuzz, Cairo, Pango, GDK-Pixbuf, ATK,
   GTK 3 — all MISSING as real upstream sources.
3. **D-Bus and dconf** (real upstream `dbus` / `dconf`; the current `os/user/*_trueunix.c`
   are ReUnix adapters and stay labelled as such).
4. **X11 server and client library for GTK 3**: the current `cmd_xorg.c`/`libx11_trueunix.c`
   is a private X11 subset, not X.Org/Xlib; GTK 3 needs Xlib/Xext/XRender/Xrandr/Xfixes
   and real font rendering.
5. **Upstream MATE components** (`mate-desktop`, `marco`, `mate-panel`, `caja`, …).
6. **GObject runtime on the guest**: `GPrivate`/TLS emulation must be fixed so the type
   system initialises (observed failure in §2).

## 5. Scores (kept separate, as required)

- Historical authenticity: unchanged — no historical source was modified; all additions are
  ReUnix C11 files or upstream tarballs compiled unmodified.
- OS compatibility: unchanged from the audit; the sysroot gained real POSIX pieces
  (iconv, libm subset, fnmatch, inet_aton, fnmatch, statvfs, mntent, etc.) that the
  conformance matrix did not yet measure.
- Desktop completeness: W3 rows updated in `docs/DESKTOP_COMPLETENESS_AUDIT.md`; real
  upstream desktop work is still **PARTIAL at the foundation layer** and the MATE session
  is **not reached**.

## 6. Follow-up (2026-12-26, second increment)

### ELF constructor support in the ReUnix userland (fixed)

Upstream GLib/GObject initialise through `__attribute__((constructor))` entries emitted
into `.init_array`. The ReUnix cross linker script (`os/user/linker.ld`) dropped
`.init_array`/`.fini_array` and `os/user/v7_crt0.S` never invoked them, so GObject's
`gobject_init_ctor` never ran and `g_type_from_name` hit a NULL type table
(`GLib-CRITICAL (recursed): g_hash_table_lookup: assertion 'hash_table != NULL'`).

- `os/user/linker.ld` now keeps `.init_array`/`.ctors`/`.fini_array`/`.dtors` with
  `__init_array_start/__init_array_end`.
- `os/user/v7_crt0.S` walks `__init_array_start..__init_array_end` before `main`.
- Verified in the guest: a probe with `__attribute__((constructor))` prints `CTOR` then
  `MAIN`; the upstream GLib-only probe (`libglib-2.0.a`, which carries `glib_init_ctor`)
  prints `GLIBONLY hello 7`.

### GObject type-system init — still open

With constructors wired, a program linked with `libgobject-2.0.a` still hangs before
`main` (no output, no shell prompt) inside `gobject_init_ctor`/`gobject_init`. The next
diagnostic step is to instrument the guest binary (or bisect `gobject_init` stages:
`_g_value_c_init`, `g_type_plugin_get_type`, `_g_value_types_init`, …) to find the stage
that spins. `GLib` core (GHashTable, g_strdup_printf, ...) is unaffected and still
passes `tests/w3/run-qemu-w3-glib-test.sh`.

## 7. Second increment (2026-12-26): GObject fixed, GIO built and run in the guest

- **GObject type-system hang root cause:** GLib's `g_type_class_ref()` guards recursive class
  initialisation with `GRecMutex`, which GLib maps to a `pthread_mutex_t` created with
  `PTHREAD_MUTEX_RECURSIVE`. The ReUnix C11 libc ignored the mutex type, so the recursive class
  ref (GParamChar → GParam) self-deadlocked inside `gobject_init()`. `pthread_mutex_t` now
  carries `type/owner/depth` (`os/user/sysroot/include/pthread.h`, `os/user/posix_shim.c`) and
  recursive mutexes are re-entrant per thread.
- **ELF constructors** subsequent to §6 also enabled `gobject_init_ctor` to run; both fixes are
  needed together.
- **GIO:** built `libgio-2.0.a` after completing the POSIX surface GLib's OS-conditional files
  need (`grp.h`, `openat`, `fdopendir`, `chown`, `IN_MULTICAST`, IPv6 predicates,
  `IN6_IS_ADDR_MC_*`, DNS `T_*`/`GETSHORT`/`HEADER`, `getnameinfo`, `mntent` `MNTOPT_*`,
  `CHAR_MAX`, `res_ninit`, `strdup`, `inet_pton`/`inet_ntop` for IPv4/IPv6, iconv ASCII alias).
- **Guest results (v0.1.0-v7 image):**
  - `tests/w3/run-qemu-w3-glib-test.sh` → `REUNIX_W3_GLIB glib=2.74.7 lookup=v7`,
    `REUNIX_W3_GLIB_OK`, `REUNIX_W3_GOBJECT type=W3Probe counter=42`, `REUNIX_W3_GOBJECT_OK`.
  - `tests/w3/run-qemu-w3-gio-test.sh` → `REUNIX_W3_GIO file=passwd path=/etc/passwd inet=(null)` → `REUNIX_W3_GIO_OK`.

## 8. Captain correction (2026-12-26): the Desktop line targets AT&T System V (SVR4.2)

The owner corrected the product direction: the ReUnix Desktop line must be based on **AT&T
System V (SVR4.2 / UnixWare 1.0)**, not the Research Unix V7 track. The V7 results above
remain valid engineering for the shared C11 sysroot/libc layer (headers, `iconv`, libm,
pthread recursive mutexes, ELF constructors, zlib/libffi/GLib/GIO) and are the layer the
Captain asked to reuse for a host cross-build of the modern stack for SVR4.2.

Known SVR4.2 base limits (from `docs/C_DESKTOP_EVALUATION.md`, `docs/KDE_CEILING.md`,
REUN-38 report): gcc 2.95.3 C89 in-guest, no pthreads/iconv in libc, 64 MiB kernel memory
ceiling, USL XWIN WGS X server = X11 protocol 11.0 (X11R5) with SHAPE + XIdle only
(no RENDER, no XRender/Xft, 8-bit PseudoColor, single visual).

Feasibility consequence: a host cross-build for SVR4.2 cannot reuse the V7 syscall backend
directly — the ReUnix C11 libc (`os/user/v7_syscalls.S`, `v7_sys.syscall`) speaks the V7/x86
kernel ABI; an SVR4.2 target needs an SVR4 ABI syscall backend (UnixWare int 0x80 / SVR4
`lcall`), an ELF/SVR4 loader-compatible layout, and an X server with RENDER (the W2 C11
wire-protocol server, PR #111) because the shipped XWIN WGS server lacks RENDER. Working the
next steps in order.

## 9. SVR4.2 syscall backend — first piece running on the AT&T System V guest

Per the owner correction (§8) the next step was the System V side of the shared C11
userland: a syscall backend for AT&T System V Release 4.2 (UnixWare 1.0).

- **Backend:** `os/user/svr4/s4_syscalls.S` — same C symbols as the V7 backend
  (`v7_read/write/open/close/stat/lseek/brk/mmap/poll/signal/…`), issuing SVR4.2
  syscalls with `lcall $0x7,$0` and the SVR4 numbers from the vendored USL source
  (`vendor/sysv/usl-svr42` `i386/uts/svc/syscall.h`), with the SVR4 error convention
  (carry set → positive errno in `%eax`, `ERESTART`→`EINTR`, `i386/lib/libc/i386/crt/cerror.s`).
- **ELF layout:** `os/user/svr4/svr4.ld` (image base `0x08049000`). Two constraints found
  empirically against the real UnixWare 1.0 kernel:
  - no `PT_PHDR` segment — SVR4.2 rejects `PT_PHDR` without `PT_INTERP`
    (`i386/uts/proc/obj/elf.c`: `if (uphdr != NULL && dyphdr == NULL) goto bad;` →
    `psignal(SIGKILL)`), so the ELF headers must not be inside a `PT_LOAD`;
  - a `PT_LOAD` with `p_filesz == 0` (a separate `.bss` segment) is rejected too; linking
    with `-z norelro` merges `.bss` into the RW `PT_LOAD`.
- **Verified in the real UnixWare 1.0 (SVR4.2) guest** (`tests/sysv/w3-s4-probe.py`,
  LEMU QEMU fork, TFTP upload, own ports 4695/26623):

  ```
  REUNIX_S4_PROBE uid=0 pid=332
  REUNIX_S4_PROBE_OK
  W3_S4_RC=0
  ```

  The probe (`os/user/cmd_w3_s4_probe.c`) is the full ReUnix C11 libc (`v7_libc.c`,
  `posix_shim.c`, `v7_pthread.c`, `v7_dl.c`) linked with the S4 syscall backend.
  Build: `tools/w3/build-svr4-probe.sh` (clang i386 freestanding + `ld.lld`).

Next: link the upstream dependency chain (zlib, libffi, GLib/GIO, then GTK 3) against this
SVR4.2 backend (freestanding static, no glibc), test under the 64 MiB kernel cap, and port
the W2 C11 RENDER-capable X server to SVR4.2.

## 10. Upstream dependency chain cross-built for SVR4.2 and verified in the UnixWare 1.0 guest

With the S4 syscall backend in place (§9), the shared ReUnix C11 sysroot gained an SVR4.2
variant and the real upstream chain was rebuilt against it and run in the AT&T System V
guest (UnixWare 1.0, **64 MiB RAM** in the Linux-style QEMU run):

| Step | Build | Guest result |
| --- | --- | --- |
| S4 sysroot | `tools/w3/build-svr4-sysroot.sh` — copy of the sysroot whose `libc.a` carries `os/user/svr4/s4_syscalls.o` and whose linker script is `os/user/svr4/svr4.ld`; `tools/w3/i386-reunix-cc` adds `-z norelro` automatically for it | — |
| zlib 1.3.1 | `tools/w3/build-svr4-chain.sh zlib` → `build-x86/w3-s4/usr/lib/libz.a` | `REUNIX_W3_ZLIB zlib=1.3.1 raw=243 compressed=177 crc32=c9b1375a` / `REUNIX_W3_ZLIB_OK` |
| libffi 3.4.6 | `tools/w3/build-svr4-chain.sh libffi` → `libffi.a` | linked into the GLib/GIO probes |
| GLib 2.74.7 + GObject | `tools/w3/build-svr4-chain.sh glib` → `libglib-2.0.a`, `libgobject-2.0.a` | `REUNIX_W3_GLIB glib=2.74.7 lookup=v7` / `REUNIX_W3_GLIB_OK`; `REUNIX_W3_GOBJECT type=W3Probe counter=42` / `REUNIX_W3_GOBJECT_OK` |
| GIO 2.74.7 | built from the same GLib tree (`gio/libgio-2.0.a`, `gmodule`, `xdgmime`) | `REUNIX_W3_GIO file=passwd path=/etc/passwd inet=(null)` / `REUNIX_W3_GIO_OK` |

Reproduce (guest image is a copy of the UnixWare 1.0 qcow2 of the LEMU kit):

```sh
REUNIX_W3_SOURCES=<tarballs> sh tools/w3/build-svr4-chain.sh all
REUNIX_SVR4_PROBE_IMAGE=<unixware10.qcow2> REUNIX_SVR4_RAM=64 \
    tests/sysv/run-w3-svr4-chain.sh
```

The runner (`tests/sysv/run-w3-svr4-chain.sh`) boots a private image copy under the LEMU
QEMU fork (ports 4695/26623), TFTP-uploads each probe, logs in, runs it and requires the
marker; final output: `PASS zlib`, `PASS glib`, `PASS gio`.

Changes needed to make the chain run on SVR4.2:

- `os/user/svr4/s4_syscalls.S`: `v7_futex` is now a user-space fallback (poll(2) 1 ms per
  turn while `*addr == val`) since SVR4.2 has no futex; GLib's mutex/cond paths keep working
  under a single CPU.
- `tools/w3/i386-reunix-cc`: adds `-z norelro` when the sysroot is the S4 one (no zero-filesz
  `PT_LOAD` allowed by the UnixWare kernel, see §9).

Known gaps on the S4 chain (unchanged): `v7_socketcall`/`v7_ipccall` are stubs (SVR4.2 uses
STREAMS/TLI, so sockets need a TLI adapter), `pthread_create` returns `ENOSYS` in the shared
posix layer, and `g_inet_address_new_from_string` returns NULL as on the V7 track.

Next: build GTK 3 (with cairo/pango/atk/gdk-pixbuf) for SVR4.2 over the ReUnix C11 X client,
and port the W2 C11 RENDER-capable X server to SVR4.2 over the framebuffer.
