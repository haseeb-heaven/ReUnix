# SVR4.2 source map and buildability assessment

Source: `vendor/sysv/usl-svr42` at `fe51183e3855ff974c1d0ecd38b8e9e00896ca36`
(see [SYSV_SOURCE_MANIFEST.md](SYSV_SOURCE_MANIFEST.md)). This map covers the SVR4.2 tree only
and does not modify the V7 track.

## Tree map

The tree is the USL SVR4.2 release source layout: `common/` is machine-independent code,
`i386/` is the i386 port, `i386at/` is the AT-compatible PC platform and build glue, and
`work/` is a small overlay used while assembling the distribution.

| Directory | Files | What it provides | Use for the KDE / hybrid-app goal |
|---|---:|---|---|
| `common/uts` | 372 | Machine-independent kernel: `fs/` (vnode, specfs, ufs/s5fs, nfs, cdfs, procfs, bfs, namefs, fifos), `io/` (STREAMS core, synchronous/asynchronous tty, line disciplines, `ldterm`, clone, pipes, sockmod), `mem/` (VM: anon/pvn segmentation, pageout, swap), `proc/` (process lifecycle, groups, sessions, credentials, priority classes, IPC), `net/` (TCP/IP, ARP/ICMP, DLPI, transport/`sockmod`/`timod`, loopback, RPC, KTLI, lock manager, DES), `svc/`, `acc/` (audit/DAC/MAC), `util/` | The actual AT&T SVR4.2 kernel implementation that UnixWare 1.0 is derived from. This is the base to rebuild from source. |
| `i386/uts` | 843 | i386-dependent kernel: segment/VM code, syscall dispatch, DDI, STREAMS headers, sockets, `io/` (tty, serial, async, memory drivers, DDI), `fs/` (i386 mount, ufs, filesystem tables), `net/` (i386 TCP/IP, KTLI, DLPI, lock manager), `svc/`, `util/`, `vpix`, `kernel.cf/` | IA-32 kernel layer and the configuration template for a rebuilt SVR4.2 kernel. |
| `i386at/uts` | 520 | AT/PC platform: `boot/`, `io/` (serial, console, keyboard, mouse, DMA, RTC, floppy/IDE/SCSI HBA, VGA/`gvid`, DLPI Ethernet, STREAMS `streamio`), `kernel.cf/`, `deflist`, `depend.rules`, `res_major`, `kernmap`, `unix.mk`, `uts.rulefile`, `svc/`, `util/` | Boot path and device drivers for QEMU's PC hardware; `unix.mk` + `uts.rulefile` are the kernel build rules. |
| `common/head`, `i386/head` | 556 KB, 112 KB | Public headers (`stdio.h`, `signal.h`, `elf.h`, `rpcsvc/`, `arpa/`, ...) | Header set for the libc/userland and the in-guest toolchain. |
| `common/lib` | 1,615 | Libraries: `libc`, `libm`, `libdl` (RTLD), `libnsl`, `libsocket`, `libw`, `libgen`, `libmalloc`, `libcrypt`, `libadm`, `libpkg`, `libiaf`, `libns`, `librpcsvc`, `libcmd`, `nametoaddr`, curses/terminfo (`xlibcurses`, `zlibeti`), `libTL` | libc source (including the missing `snprintf`/`setenv` work), sockets/NIS, dynamic loading for KDE shared libraries and plugins. |
| `i386/lib` | 308 | i386 libc glue (`crt0`, syscall stubs, string/memory assembly), libm, libdl, malloc, genIO | ABI-specific libc pieces and startup code for 32-bit SVR4.2 binaries. |
| `common/cmd` | 6,742 | Userland commands: `sh`, `fs.d`, `sccs`, `debug`, `sdb`, `csh`, `awk`, `sed`, `grep`, `find`, `tar`, `cpio`, `bnu`, `streams`, `cmd-inet` (Internet daemons/clients), `sgs` tools, mailbox/mail, print, packages | Original AT&T Unix apps for the hybrid rule (labelled ORIGINAL); also tools needed to build and install a source-built system. |
| `i386/cmd` | 915 | i386 commands and the SGS toolchain sources (`sgs/acomp`, `cpp`, `as`, `cg`, `ld`, `optim`, `m4`, ...), `sgs` for i386, `crash`, `kdb`, `initpack`, `fs.d`, `shell` | SGS is the USL toolchain that `i386at/uts/uts.rulefile` expects (`i386as`, `i386ld`, `i386cc`, ...). |
| `i386at/cmd` | 180 | PC platform commands (`boot`, `init`, `vtlmgr`/virtual terminals, `kdb`, packaging tools) | Platform console and boot utilities. |
| `common/X11R5` | 5,134 | X11R5: `server/{dix,ddx,os}`, `lib/` (`X` Xlib, `Xt`, `Xaw`, `Xmu`, `Xau`, `Xdmcp`, `Xol` Open Look toolkit, `Dt` desktop toolkit, `3.2Xlib`, `scoXlib`, `Gizmo`, `Memutil`, `DnD`), `extensions/`, `include/`, `clients/` (twm, xterm, xclock, xprop, xrdb, xdm, ...), `uslclients/` (`olwm`, `olam`, `olpixmap`, `olprintscreen`, `dtcalc`, `dtclock`, `dtedit`, `dtmail`, `dtsched`, `dtadmin`, `xauth`, `xdm`, `xinit`, `xterm`, ...), `contrib/` (xlock, xloadimage, xsol, ...), `fonts/`, `rgb/` | The AT&T X11R5 base and the missing Xaw/Xmu/Xol headers and libraries the Stage 3 KDE work had to shim. The desktop applications are ORIGINAL/HYBRID material under the hybrid-app rule. |
| `i386/xcpcmd`, `common/xcpcmd`, `common/xcplib` | — | Cross-platform (xcp) host/client command and library packaging | Build/distribution support for mixed hosts. |
| `common/pkg`, `i386/pkg`, `i386at/pkg` | — | Package prototypes and menus (`inet`, `nfs`, `nsu`, `face`, `ccs`, `bkrs`, `cdfs`, `dfs`, `pci`, ...) with `copyright` files | Package metadata; `i386/pkg/ccs` and `i386/pkg/sgs` describe the compiler/SGS delivery. |
| `i386/ktool` | — | `idtools/` kernel configuration tools (`idbuild`, `idinstall`, `unixsyms`) and `ktool.mk` | Required to build/configure a kernel from source. |
| `i386at/:mk*` | — | `:mkmerge`, `:mkuts`, `:mkhead`, `:mkcmd`, `:mkuts`, ... release build scripts | Header installation and orchestration for the kernel build. |
| `work/` | 118 | Overlay: `work/cmd/usr.bin`, `work/cmd/usr.sbin`, `work/lib/libsocket`, `work/yhtpip` headers | Distribution overlay; not needed for the kernel build. |

### Feature-to-source mapping

| Goal | SVR4.2 source |
|---|---|
| Bootable AT&T Unix System V kernel | `common/uts`, `i386/uts`, `i386at/uts`, `i386/ktool/idtools` |
| libc for Qt 1.44 / KDE 1.1.2 | `common/lib/libc`, `i386/lib/libc`, `common/head`, `i386/head` |
| Missing X11R5 headers/libraries (`Xaw`, `Xmu`, `Xpm`) | `common/X11R5/lib/{Xaw,Xmu,Xpm-in-contrib}`, `common/X11R5/include`, `common/X11R5/contrib` |
| X server in QEMU | `common/X11R5/server/{dix,ddx,os}` plus the UnixWare vga256 DDX in the guest kit |
| Shared-library / plugin loading | `common/lib/libdl`, `i386/lib/libdl`, `common/lib/libc/rtld` |
| TCP/IP and STREAMS userland | `common/uts/net`, `i386/uts/net`, `common/uts/io`, `i386/uts/io`, `common/lib/libsocket`, `common/lib/libnsl`, `common/cmd/cmd-inet` |
| Desktop apps for the HYBRID rule | `common/X11R5/uslclients` (`olwm`, `dt*`, `xterm`, ...), `common/X11R5/clients` (twm, xclock, xman, ...), `common/cmd` (ed, vi/ex, awk, sed, ...) |

## Buildability assessment (2026-12-25)

Environment: macOS arm64 host with QEMU 11.2.0; guest is an isolated copy of the Stage 3
UnixWare 1.0 image (SVR4.2-derived) with `/opt/gcc295/bin/gcc` 2.95.3. Source subsets
`common/head`, `i386/head`, `common/uts`, `i386/uts`, `i386at/uts`, `common/lib/libc`,
`i386/lib/libc` were transferred into the guest by TFTP and extracted at `/work/src42`.
Full transcript: [sysv-source-build-probe.txt](evidence/sysv-kde-eval/sysv-source-build-probe.txt).

**What worked**

- `gcc 2.95.3` compiled libc modules with the tree headers directly:
  `common/lib/libc/port/gen/strlen.c`, `atoi.c`, `stdio/_filbuf.c` → rc 0.
- `gcc 2.95.3 -D__STDC__=0` compiled kernel C modules with
  `-D_KERNEL -D_KERNEL_HEADERS -Di386 -DSTATIC= -DVPIX -DMERGE386 -DEVGA -DWEITEK`
  and include paths `-I. -Ii386/uts -Icommon/uts -Ii386at/uts -Icommon/head -Ii386/head`:
  `common/uts/proc/pgrp.c`, `cred.c`, `pid.c`, `common/uts/fs/fio.c`, `common/uts/io/strcalls.c`
  → rc 0 (only a `strcmp` built-in warning from `i386/uts/svc/systm.h:78`).
- The guest's own USL `cc -Xt -Kieee -Ki486` compiled `pgrp.c` without the `-D__STDC__=0`
  workaround → rc 0.

**First failure**

Compiling `common/uts/proc/pgrp.c` with gcc 2.95.3 in its default ANSI mode fails before any
code generation:

```text
i386/uts/proc/ucontext.h:46: parse error before `sigset_t'
i386/uts/fs/procfs/procfs.h:132: parse error before `sigset_t'
...
```

`sigset_t` in `i386/uts/proc/signal.h` is guarded by
`#if (__STDC__ - 0 == 0) || defined(_POSIX_SOURCE) || defined(_XOPEN_SOURCE)`. GCC 2.95.3's
default `__STDC__ == 1` skips that branch; the release build expects the USL CCS `-Xt`
(transition) environment where `__STDC__ == 0`. Passing `-D__STDC__=0` fixes the parse
failure.

**Actual tree build system failure**

Running the tree's own kernel make for the first subsystem:

```sh
cd /work/src42/i386at/uts
UTSRULES=/work/src42/i386at/uts/uts.rulefile ROOT=/work/src42/root MACH=i386 TOOLS=/usr/ccs \
  /usr/ccs/bin/make -f unix.mk util
```

fails at the first tool invocation:

```text
UX:sh (sh): ERROR: i386make: Not found
```

The rules require the SVR4.2 i386 cross-toolchain (`i386make`, `i386cc -Kieee -Ki486 -Xt`,
`i386as`, `i386ld`, `i386m4`, `i386nm`, ...) and kernel config tools such as
`i386idinstall`/`idbuild`. None of those are present in UnixWare 1.0: `/usr/ccs/bin/i386cc`,
`/usr/ccs/bin/i386as`, `/usr/ccs/bin/i386ld`, `/etc/conf/bin/i386idinstall` are absent. A full
kernel build needs either that toolchain or wrappers/ports for it (see
[SYSV_REBUILD_PATH.md](SYSV_REBUILD_PATH.md)).

**Not claimed:** no full kernel, libc archive, or bootable SVR4.2 image has been built from
this tree yet. Only individual modules compiled.
