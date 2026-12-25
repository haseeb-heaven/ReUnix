# System V + real KDE track — Stage 1 evaluation

- **Status:** Stage 1 research complete; track proposed in ADR-006. No product code, kernel, or desktop change.
- **Scope:** Establish whether an AT&T System V base can be booted and whether historical KDE 1.x / Qt 1.4x can run on it. This track is separate from the Research Unix V7 / IA-32 track and must not touch `os/kernel`, `gui/ude`, or any V7 branch.
- **Date:** 2026-12-25
- **Evidence basis:** Local inspection of shallow clones of the two source repositories, source inspection of Qt 1.44 and KDE 1.1.2, and QEMU boot attempts on the host (macOS arm64, QEMU installed, `qemu-system-i386` from Homebrew). All cloned/downloaded material lives outside the repository in `~/.capy/work/sysv/`. No restricted source was copied into this repository.

## 1. Source candidates from issue #62

### 1.1 `calmsacibis995/usl-svr42` — UNIX System V Release 4.2 (primary candidate)

| Field | Value |
|---|---|
| Repository | https://github.com/calmsacibis995/usl-svr42 |
| Commit inspected | `fe51183e3855ff974c1d0ecd38b8e9e00896ca36` (2026-01-07, "Restored destroyed filenames (#1).") |
| Default branch | `main` |
| Size | 18,594 files (~154 MB working tree, excluding `.git`) |
| Repository license | **None declared** (`license: null` on GitHub) |

**File inventory by area** (file counts from the working tree):

| Area | Paths | Files | Notes |
|---|---|---:|---|
| Kernel (UTS) | `common/uts` (372), `i386/uts` (843), `i386at/uts` (520) | 1,735 | Machine-independent `acc/fs/io/mem/net/proc/svc/util`, i386 and i386at ports, boot code, drivers, `kernel.cf`, `unix.mk` |
| libc / headers | `common/lib/libc` (305), `i386/lib/libc` (274), `common/head` (119), `i386/head` (17) | 715 | ELF runtime linker `rtld/`, `libdl`, `libm`, `libmalloc`, `libsocket`, `libnsl`, `libTL`, `libpkg`, `libcrypt`, `libl`, curses |
| Userland | `common/cmd` (6,742), `i386/cmd` (915), `i386at/cmd` (180), `common/ucbcmd` (712), `i386at/sysinst` (150) | 8,699 | `sh`, `ksh`, `csh`, `vi`, `make`, `pkgadd`/OAM, RFS/NFS/DFS admins, `sgs` C toolchain sources, installer |
| X11R5 | `common/X11R5` | 5,134 | Server (`server/`: dix 291 files incl. ddx mi/mfb/sdd with **vga16** and **vga256**), clients (218), `uslclients` (1,554: `olwm`, `xdm`, `xterm`, `xinit`, DeskTop clients), Xlib (438), Xt (85), Xaw (109), Xol (475), Xmu, DnD, Xau, Xdmcp, Dt (27), fonts (797), extensions (Shape, XInput, XShm, XTest, MITMisc) |
| Open Look / Motif | Xol + `olwm` + `Dt` present; **Motif absent** | — | `libXm`/`Mrm` not in the tree. Standalone `libXpm` not in the tree (`xpm.c` is embedded in a few clients such as `xsetroot`, `Dt`, `wksh`) |
| Networking | `common/uts/net` (TCP/IP, KTILI), `i386/uts/net` (tcpip/ktli/sockmod), `common/lib/libsocket`, `common/lib/libnsl`, `common/lib/libTL`, `common/lib/nametoaddr` | — | STREAMS-based sockets/TLI, TCP/IP, NFS/RFS admin commands |
| Build scripts | `i386at/:mk*` (23 scripts), `i386/ktool`, `i386at/uts/unix.mk`, `common/X11R5/Imakefile` | — | Shell/make build expecting an existing SVR4 host with cross tools (`${Tools}/usr/ccs/bin/i386env`, `i386make`) |

**Completeness / buildability:** the tree contains the kernel, libc, userland, X11R5 server and clients, and the SGS C toolchain sources (`acomp`, `acpp`, `as`, `ld`, `cof2elf`, `libelf`). It has **no build README**; the only README is one line. The build scripts require an SVR4 build host (`ROOT`, `TOOLS`, `MACH=i386at`, `CPU=i386`) and do not run on this macOS arm64 host. Not proven buildable from this checkout.

**Licensing / copyright (file-level):**
- `UNPUBLISHED PROPRIETARY SOURCE CODE OF UNIX System Laboratories, Inc.` appears in 11,210 source files (`.c/.h/.s/.S/.mk`).
- USL + AT&T "All Rights Reserved" copyright notice in 10,263 `.c/.h` files; only 1,079 `.c/.h` files carry MIT/X Consortium notices (X11R5 portions).
- No repository-level licence; no COPYING; one packaging licence file `i386at/pkg/license`.
- **Redistribution status: unresolved / proprietary.** The repository is a source-availability artifact, not a grant to redistribute or modify. No USL/AT&T source is copied into ReUnix. Reference and manifests only.

### 1.2 `calmsacibis995/svr4-src` — UNIX System V Release 4 Version 3 (secondary)

| Field | Value |
|---|---|
| Repository | https://github.com/calmsacibis995/svr4-src |
| Commit inspected | `7dabeda6fc10bd1bbd1a84d502f05642b1bf0c9e` (2025-05-22) |
| Size | 11,820 files; `uts/` 1,111, `cmd/` 6,725, `lib/` 1,831, `ucbcmd/` 721, `arch/` 523, `proto/` 52 |
| Display stack | **No X11**, no Motif/Open Look |
| Build docs | `proto/i386/README`: builds inside an existing SVR4 host using the C Software Development Set 4.1.5; source includes compiler sources |
| Licence | Same USL/AT&T unpublished-proprietary notices; no repository licence |
| Media | README links an author-built installation archive: https://archive.org/details/svr4-v3.7z |

---

## 2. SVR4.2 vs KDE 1.x — exact gap list

Target chosen for the historical-KDE evaluation: **KDE 1.1.2** (LGPL/GPL) on **Qt 1.42/1.44** (Qt Free Edition, GPL since 2000), as recorded in `docs/KDE_FEASIBILITY.md`.

### 2.1 X11R5 (shipped by SVR4.2) vs what Qt 1.44 / KDE 1.1.2 need

Verified from the sources:

- **Qt 1.44 `PORTING`** states: "The new platform needs Xlib for X11R5 or newer. Motif is not required." It requires a C++ compiler with **multiple inheritance and templates**; exception handling and RTTI are *not* required. Qt 1.44 ships a `configs/unixware-g++-shared` platform config, and UnixWare 1.x is the commercial SVR4.2-derived system.
- **Qt 1.44** includes: `X11/Xlib.h`, `Xutil.h`, `Xos.h`, `Xatom.h`, `Intrinsic.h`, `Shell.h`, `StringDefs.h`, Xaw widgets, `extensions/shape.h`, `extensions/XShm.h`, `Xmu/StdCmap.h`, `Xlocale.h`. It uses XIM (`XOpenIM`, `XCreateIC`, `XSetLocaleModifiers`) and Shape/Shm. **No Xft, XRender, Xkb, Xinerama, XRandR, or Xcursor usage** was found in `qt144/src`.
- **KDE 1.1.2** (`kde1-kdelibs` + `kde1-kdebase`, 1.1.2 release) includes: `X11/Xlib.h`, `Xutil.h`, `Xatom.h`, `Xos.h`, `keysym.h`, `extensions/shape.h`, `Xresource.h`, `cursorfont.h`, `Xmd.h`, `Intrinsic.h`, `Xdmcp.h`, `Xauth.h`, `Xlibint.h`, `Xfuncs.h`, and optional `X11/xpm.h`. All of those headers and the Shape extension are present in the SVR4.2 X11R5 tree.
- **Real R6 gaps found:** none that are hard requirements for Qt 1.44 / KDE 1.1.2. Two conditional items:
  - `X11/extensions/scrnsaver.h` appears only in the 2016 modern `compat/kde1-screenlockinvoker.cpp` shim in the GitHub mirror, not in the historical KDE 1.1.2 code path. X11R5 has no XScreenSaver extension; no change needed for the historical session.
  - `X11/xpm.h` is guarded by `HAVE_XPM` (kscreensaver). SVR4.2 has no standalone `libXpm` but ships `xpm.c` in several clients; compile it as a small library or build KDE without XPM.
- **X11R5 server:** the SVR4.2 DDX is `sdd` with `vga16` and `vga256`; there is no Xvfb in the tree. QEMU's std VGA is a target for retesting with the vga16 server.

**Conclusion:** X11R6 is *not* a proven blocker for Qt 1.44/KDE 1.1.2; the X11R5 tree shipped in SVR4.2 supplies the required headers, extensions and libraries. The remaining X11 work is build integration (X11R5 Imake/headers vs modern autoconf expectations), not an R6 API port.

### 2.2 libc gaps (SVR4.2 libc vs glibc/Linux expectations)

Source checks in `usl-svr42/common/lib/libc` and `common/head`:

| Need | SVR4.2 status |
|---|---|
| ANSI C stdio, POSIX.1/SVID calls | Present |
| `mmap`, `poll`, `select`, `strdup`, `getcwd`, `dlopen` | Present (`rtld/`, `dllib.h`) |
| `pthread_create` / threads | **Absent.** No pthread/thread headers or `libthread` in the tree. Qt 1.44 and KDE 1.1.2 are single-threaded; this is not a blocker for KDE 1.x (only for later Qt 2/KDE 2+). |
| `snprintf`, `vsnprintf` | **Not found** in this libc tree; only `printf/vfprintf/sprintf/vsprintf` sources. Needs a compatibility shim or libc addition if Qt/KDE call them. |
| `setenv`, `unsetenv` | **Not found** in libc (`libiaf/iaf/setenv.c` is unrelated); add a compat shim. |
| `fnmatch`, `getaddrinfo`, `readdir_r` | Not found in libc/headers; KDE configure treats some as optional, but verify at port time. |
| ELF shared-library runtime | Present: ELF (`common/head/elf.h`, `i386/uts/proc/obj/elf.c`), `cof2elf`, `rtld`, `libdl`, `ldd`. |
| Sockets | STREAMS/TLI sockets + `libsocket`/`libnsl`; POSIX socket APIs are available through SVR4 libs. |
| C++ runtime (`libstdc++`/`libg++`) | **Absent** — no C++ compiler or runtime in the tree. |

### 2.3 Toolchain / dynamic linking / host requirements

- **Compiler shipped:** SGS C toolchain sources only (`acomp/acpp/cg/as/ld/cof2elf/libelf`). No C++ compiler, no cfront, no g++.
- **C++ need:** any gcc 2.7.2–2.95.3-class compiler supporting multiple inheritance and templates (g++ 2.95.3 / egcs 1.1.2 is the KDE 1.1.2-era choice). Target is ELF i386 SVR4; `g++ -fPIC` + SVR4 `ld` should produce `.so` for `rtld`.
- **Build host for SVR4.2 source:** the `:mk*` scripts require an existing SVR4 host with `usr/ccs/bin/i386env` and `i386make`. On macOS arm64 with clang/lld this source cannot be built directly. The realistic bootstrap is: install SVR4 (SVR4.0 v2.1 media boot in QEMU, with the SCDE C compiler) → use that compiler to build the SVR4.2 SGS tools/kernel or a g++ port *inside the SVR4 guest*. A Linux host would help packaging/cross-checking, but does not remove the need for an SVR4 bootstrap compiler.
- **QEMU i386:** `qemu-system-i386` (Homebrew) boots SVR4 in TCG on this arm64 host. SVR4's boot probe has `MEMRANGE` capping at 64 MB; use 64 MB for boot/install. A 496 MB qcow2 hard disk is enough for the base install (as in the referenced self-hosting procedure); KDE/Qt build needs a second ~500 MB–1 GB disk. KDE 1.1 runtime floor is ~32 MB RAM (64 MB recommended). No threads, no Linux kernel interfaces, no `/proc` requirement beyond SVR4's own `/proc`.

---

## 3. Bootability assessment

### 3.1 Media found

| Media | Source | SHA-256 | Result |
|---|---|---|---|
| AT&T UNIX System V/386 **Release 4.0 Version 2.1** base floppy 1 | https://archive.org/details/att-unix-sysv-386-r4.0v2.1 (`RawImages/UNIX_SYSVr4v21_01_base_01of10.img`) | `68d1a89e92599b723342ef4020432efc8ccc4ad30e3d63645573a0e7f2f9ffb3` | **PASS (installer boot)** — boots to the "Please insert the UNIX System 'Base System Package' Floppy Disk 2" prompt |
| UnixWare 1.1 Personal Edition (SVR4.2-derived commercial system) ISO | https://archive.org/details/pe_20210228 (`CDROM/pe.iso`) | `70840d5a22fda6b9376d3115e46b77745f657a022d3a17fbad2995a4422f769e` | **FAIL** — QEMU BIOS: "Boot failed: Could not read from CDROM (code 0004)", "not a bootable disk" |
| UnixWare 1.1 1.44 MB floppy "install 1 of 3.img" | same item | `1cf6a3621f45ef57c43c4abe0904282230802bc2c56cacb74f0754d502dff585` | **FAIL** — "Boot failed: not a bootable disk" |
| UnixWare 1.1 1.2 MB floppy "Boot 1 of 3.img" | same item | `4244318a9d9c69ece1ee056caaab35d60075216c3fe0e9121146341f842c3994` | **FAIL** — "Boot failed: not a bootable disk" |
| Pure USL SVR4.2 binary install media | — | — | **BLOCKED** — no bootable SVR4.2 image found on archive.org in this pass; WinWorld's "AT&T UNIX System V Release 4 Version 2.1" is the 4.0 v2.1 release, not the 1992 SVR4.2 release |

### 3.2 Exact attempt (raw evidence)

Command (headless QEMU, monitor screendump; monitor helper in `~/.capy/work/sysv/qemu_boot_test.py`):

```sh
qemu-img create -f qcow2 hda.qcow2 496M
qemu-system-i386 -m 64 -display none -vga std -boot a \
  -fda svr4_base01.img -hda hda.qcow2 \
  -serial file:svr4v21.serial.log \
  -monitor unix:svr4v21.mon,server,nowait
# monitor: screendump svr4v21.screen.ppm; info registers
```

Serial log: empty (SVR4 console is VGA, not serial by default). Monitor `info registers` at HLT=1 (system idle at prompt). Screen capture text:

```
AT&T UNIX System V/386 Release 4.0 Version 2.1
...
Please insert the UNIX System "Base System Package"
Floppy Disk 2 and then strike ENTER._
```

Screenshot: [docs/evidence/sysv-kde-eval/svr4v20-v21-installer-boot.png](evidence/sysv-kde-eval/svr4v20-v21-installer-boot.png).
UnixWare failure screenshot: [docs/evidence/sysv-kde-eval/unixware11-iso-boot-fail.png](evidence/sysv-kde-eval/unixware11-iso-boot-fail.png).

**Interpretation:** QEMU i386 boot of AT&T SVR4 i386 media is proven feasible on this host. The exact SVR4.2 base is still BLOCKED on media availability (SVR4.0 v2.1 is a close predecessor and can be the bootstrap host; SVR4.2 pure binary image not yet obtained). A full installation and login prompt were **not** reached, so boot to shell is unverified.

---

## 4. Buildability assessment

| Question | Answer |
|---|---|
| Build SVR4.2 kernel from source on macOS arm64 with clang/lld? | **No.** Build scripts require an SVR4 host (`${Tools}/usr/ccs/bin/i386env`, `i386make`); kernel is K&R-era C + i386 assembly; no SVR4 headers/toolchain on macOS; no Docker on this device. |
| What is the historical toolchain? | USL SGS (`acomp`, `acpp`, `as`, `ld`, `cof2elf`) emitting ELF; kernel link via `idbuild`; build rooted in `ROOT` with `TOOLS`. Bootstrap requires an SVR4 C compiler (SCDE). |
| Realistic route | 1) Boot/install SVR4.0 v2.1 in QEMU with SCDE (`/usr/ccs/bin/cc`). 2) Build/move SGS or g++ 2.95.3 inside the guest (or cross-build with the guest compiler as bootstrap). 3) Build SVR4.2 kernel/userland from `usl-svr42` inside the guest using the `:mk*` scripts. 4) Build X11R5 from the same tree with Imake. |
| Linux machine needed? | Helpful for faster packaging and cross-checking; not a substitute for the SVR4 bootstrap compiler inside QEMU. Request only after the SVR4 host is installed and the g++ source tree is staged. |

---

## 5. Stage plan

Acceptance evidence for every milestone = exact command, exit code, raw output, and (where graphical) a QEMU screendump stored under `docs/evidence/sysv-kde-eval/`.

| Milestone | Deliverable | Testable acceptance criterion | Cost / risk |
|---|---|---|---|
| **M0 — SVR4 boot** | Bootable SVR4.2 (or SVR4.0 v2.1 as staging) installation in QEMU | Installer boots; after disk install, boots to login prompt and a login shell runs (`uname -a`, `echo`), raw log + screenshot recorded. Current status: SVR4.0 v2.1 installer prompt PASS; SVR4.2 media BLOCKED. | 1–2 days; media availability, no NIC in QEMU (floppy/ISO transfer only) |
| **M1 — C compiler on SVR4** | SCDE `cc` verified on installed guest | `cc hello.c && ./a.out` prints marker; raw output recorded | 0.5 day; SCDE media must be located (Base + SCDE floppies) |
| **M2 — C++ toolchain** | g++ 2.95.3 / egcs 1.1.2 built or obtained for SVR4 ELF | Compile/run C++ program using templates + multiple inheritance; build and load an ELF shared library (`dlopen` smoke) | 1–3 weeks; highest schedule risk (old GCC bootstrap, ELF/`ld` flags) |
| **M3 — X11R5 server** | X11R5 vga16 (or vga256) server running in QEMU | `X` starts, `xclock`/`xterm` display; screendump recorded; `xdpyinfo` succeeds | 2–5 days; VGA16 DDX under QEMU std VGA must initialize |
| **M4 — Qt 1.44** | Qt 1.44 built against SVR4 X11R5 and delivered libc shims (`snprintf`, `setenv`) | Qt 1.44 builds; a widget demo (`examples/`) runs; moc runs; shared Qt library loads | 1–2 weeks; libc shims + X11R5 header mismatches |
| **M5 — KDE 1.1.2 core** | `kdesupport`, `kdelibs`, `kdebase` build (`kwin`, `kpanel`, `kfm`, `kdesktop`) | Full link succeeds; `kwin --version`/binary starts against Qt; XPM optional | 2–4 weeks; autoconf-era configure on SVR4, XPM/fonts |
| **M6 — KDE session** | Live KDE 1.1 session in QEMU | `startkde` starts `kwin` + `kpanel` + `kfm` + `kedit`; screendump shows desktop with windows; session login documented | 1–2 weeks; input/display and session startup |
| **M7 (optional) — SVR4.2 source build** | Kernel/userland rebuilt from `usl-svr42` | Built `unix` boots in QEMU and reaches login; diff of build outputs recorded | 2–6 weeks; licensing gate must be cleared first |

**Overall cost:** consistent with `docs/KDE_FEASIBILITY.md`: 12–36 person-months for a minimal KDE 1 working session (the ladder above is the lower end if a g++ port succeeds). Stage 1 cost so far: ~0.5 person-day of agent time and ~250 MB of temporary downloads outside the repo.

**Stop conditions:**
- Owner declines the USL/AT&T licensing route, or a legal review prohibits using/redistributing SVR4.2 source — stop before M0/M7.
- No SVR4.2 install media and no way to bootstrap SVR4.2 from SVR4.0 v2.1 + SCDE after one focused attempt.
- g++ 2.95.3 cannot be made to build/link ELF i386 on SVR4 after two attempts (e.g. libc/ABI/ld blockers).
- X11R5 vga16 server cannot initialize under QEMU despite DDX alternatives (then evaluate X11R6 server built specifically on SVR4 — cost spike).

---

## 6. What is needed next

1. **Owner decision on licensing**: SVR4.2 source is USL/AT&T proprietary with no repository licence. Confirm that evaluation use and any later redistribution or modification are acceptable, or keep this track strictly reference-only. No USL source has been copied into the repo.
2. **One of**:
   - SVR4.2 binary installation media (pure AT&T SVR4.2, e.g. "UNIX System V Release 4.2" floppies/CD), or
   - approval to proceed with the SVR4.0 v2.1 + SCDE bootstrap path as the staging host, and the Base + SCDE floppies from `att-unix-sysv-386-r4.0v2.1`.
3. Optional: a Linux machine for faster source staging and cross-checks once the SVR4 guest is installed.

## Appendix — commands and paths

- Source clones (outside repo): `~/.capy/work/sysv/usl-svr42`, `~/.capy/work/sysv/svr4-src`.
- Qt 1.44 and KDE 1.1.2 analysis copies (outside repo): `~/.capy/work/sysv/qt144`, `~/.capy/work/sysv/kde1-kdebase`, `~/.capy/work/sysv/kde1-kdelibs`.
- Boot media and screenshots (outside repo): `~/.capy/work/sysv/boot/`.
- QEMU helper: `~/.capy/work/sysv/qemu_boot_test.py` (fresh qcow2, `-m 64 -vga std`, screendump at 10/18/26 s).
- No SVR4 source was committed; evidence under `docs/evidence/sysv-kde-eval/` contains only screenshots of QEMU captures.
