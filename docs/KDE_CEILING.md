# KDE ceiling on AT&T Unix (System V) — what can build and why

This document records the hard ceiling for the owner requirement "use the latest KDE" on a strictly
AT&T Unix base. The base under test is **UnixWare 1.0 Personal Edition** (Univel / USL, `uname -a` =
`UNIX_SV uxw 4.2 1 i386 386/AT`, i.e. SVR4.2-derived, 32-bit i386, 64 MiB guest) running in QEMU on
the ReUnix System V track. No ReUnix V7 or IA-32 kernel code depends on any of this.

## Verdict in plain terms

**The newest KDE generation that builds and runs on AT&T Unix today is KDE 1.1.2 on Qt 1.44**
(stage 3, PR haseeb-heaven/reunix#81: `kwm`, `kpanel`, `krootwm` on X11R5). **KDE 2.x (Qt 2.3.x) and
KDE 3.x (Qt 3.3.x) are the first wall**: they need a newer C++ runtime, more RAM than the SVR4.2 guest
provides and, from KDE 3 on, pthreads and an X11R6 stack that SVR4.2 does not ship. **KDE 4/Plasma
5/Plasma 6 are out of reach by construction**: they need a 64-bit Linux-class libc, D-Bus, udev,
logind and a DRM/KMS + EGL Wayland compositor — none of which exist in AT&T SVR4.2. The detailed
Plasma 6 requirement table is below; the only way to run Plasma 6 would be to abandon AT&T Unix as
the OS base, which the owner's rule forbids.

## Requirement vs AT&T Unix — generation table

| KDE generation | Minimum stack | What it demands from the OS | Verdict on AT&T SysV (UnixWare 1.0 / SVR4.2, i386) | Evidence |
|---|---|---|---|---|
| **KDE 1.1.2 (1999)** | Qt 1.42–1.44, C++ with templates and multiple inheritance | X11R5 headers/libs (Xlib, Xext, Xaw, Xmu, Shape, XShm), optional Xpm, ELF shared objects + `rtld`, no threads, 32–64 MiB RAM, 32-bit i386 | **REACHABLE — built and run.** g++ 2.95.3, Qt 1.44, KDE 1.1.2 `kdesupport`/`kdelibs`/core `kdebase`, session on `:0` | Stage 3: `docs/SYSV_KDE_TRACK.md` §3, `docs/evidence/sysv-kde-eval/unixware10-kde112-desktop.png` |
| **KDE 2.x (2000–2002)** | Qt 2.3.x, C++ with exceptions (preferably gcc 2.95.x), automake/autoconf only for regenerating; libxml2 ≥ 2.4.8 optional (help ioslave); libjpeg/libpng/zlib; aRts embedded in kdelibs (pthreads) | X11R5 is sufficient with `-no-xft -no-sm` (Xft/XRender optional); needs much more compile memory than 64 MiB for Qt's generated CJK tables; kdelibs includes aRts which needs POSIX threads | **PARTIAL / BLOCKED.** Qt 2.3.1 configures on SVR4.2 (threads off, Xft off) and all its library translation units compile after stubbing the CJK codecs, but the final link fails (`ld: ... Memory exhausted`) in the 64 MiB guest; aRts/pthreads has no library on SVR4.2 | Stage 5: §"Stage 5 attempt", `docs/evidence/sysv-kde-eval/unixware10-qt2-attempt.txt` |
| **KDE 3.x (2002–2008)** | Qt 3.3.2+, C++98 with exceptions (gcc 3.x preferred, 2.95.x minimal), aRts + pthreads, kdelibs/kdebase, libxml2 ≥ 2.3.13, pkg-config, libjpeg/libpng | X11R6, Xft/fontconfig/freetype for anti-aliased fonts, XRender; KDE 3 uses KThread/DCOP and aRts; ~128–256 MiB RAM; pthreads | **NOT REACHABLE.** Qt 3.3.8's own configure aborts building `qmake` with `virtual memory exhausted` in the 64 MiB guest; SVR4.2 also has X11R5 (no Xft/fontconfig/XRender stack) and no pthread headers or `libpthread` | Stage 5: §"Qt 3.3.8 attempt", log excerpt |
| **KDE 4.x (2008–2014)** | Qt 4.8, C++98/03, CMake, D-Bus, Solid (HAL/udev), Phonon, KDE libs split into modules | D-Bus, udev/HAL, X11 + XRender/Xcomposite, pthreads, shared memory, 512 MiB+ RAM, i386/x86-64 with modern libc | **NOT REACHABLE.** No D-Bus, no udev/HAL, no modern libc (snprintf/gettext/locale gaps), 64 MiB RAM | requirement survey in `docs/KDE_FEASIBILITY.md`; no build attempted |
| **Plasma 5 (2014–2024)** | Qt 5.7+, KDE Frameworks 5, KWin, X11 or Wayland | Wayland needs DRM/KMS, EGL/GBM, libinput, libxkbcommon, udev, logind, D-Bus; glibc-class libc; 64-bit recommended; ~1.5–2 GiB RAM; OpenGL 2.0+ GPU | **NOT REACHABLE.** None of DRM/KMS, EGL, udev, logind, D-Bus, glibc-class libc or 64-bit exist on SVR4.2 i386 | requirement survey and Plasma 6 table below |
| **Plasma 6 (2024–)** | Qt 6.6+, KDE Frameworks 6, C++17/20, KWin on Wayland (X11 fallback), CMake, D-Bus, udev, logind, PipeWire, libinput, libdrm/libgbm/EGL, fontconfig/freetype/harfbuzz, glibc 2.35+ class libc, x86-64 | See the line-by-line table below | **NOT POSSIBLE on AT&T Unix.** It is a Linux-graphics-platform desktop; porting it to AT&T SVR4.2 would mean recreating the Linux kernel's graphics/input/device/session stack, which contradicts the AT&T Unix-only rule | this document, §Plasma 6 |

## KDE Plasma 6 — verified requirements and line-by-line verdict against AT&T Unix

Official sources (fetched 2026-12-25):

- KDE MegaRelease 6 announcement: <https://kde.org/announcements/megarelease/6/> — "KDE Plasma is a
  modern, feature-rich desktop environment for Linux-based operating systems"; "a migration to the
  modern Linux graphics platform, Wayland"; X11 session kept as a legacy fallback.
- Plasma 6.0 release notes (packager notes): <https://community.kde.org/Plasma/Plasma_6.0_Release_notes>
  — "Plasma 6 requires Qt 6.6."
- KDE Frameworks policies: <https://community.kde.org/Frameworks/Policies> — Frameworks follow the
  current C++ standard for their build (C++20 as of December 2025), CMake-based, Qt 6-based.
- Qt 6 build requirements: <https://doc.qt.io/qt-6/cmake-get-started.html> — "Qt 6 requires a compiler
  supporting C++ v17 or later".

| # | Plasma 6 requirement | Source | AT&T Unix (UnixWare 1.0 / SVR4.2, i386) today | Verdict |
|---|---|---|---|---|
| 1 | **Qt 6.6 or newer** | Plasma 6.0 release notes | No Qt 6 exists for SVR4.2; Qt 1.44 is the only Qt built on the guest; Qt 2.3.1 configures but does not complete in 64 MiB | **Missing** |
| 2 | **C++17 (Qt 6) / C++20 (KF6) compiler** | doc.qt.io Qt 6; KDE Frameworks policies | Guest compiler is g++ 2.95.3 (1999-era C++98 subset). No gcc 7+/clang port exists for SVR4.2 i386; the SVR4 SGS `cc` is K&R/C89 | **Missing** |
| 3 | **KDE Frameworks 6 + extra-cmake-modules + CMake ≥ 3.16** | community.kde.org/Frameworks/Policies | No CMake, no KF6; guest build system is autoconf/make 3.70; SVR4.2 has no C++20 stdlib (`libstdc++` 2.95.3) | **Missing** |
| 4 | **KWin 6 compositor on Wayland (X11 session is legacy)** | MegaRelease 6 announcement | SVR5/SVR4 UnixWare 1.0 has no Wayland, no compositor; X server is X11R5 VGA DDX | **Missing** |
| 5 | **DRM/KMS + libdrm + libgbm + EGL/GBM + OpenGL ES 2.0 driver** | Wayland/KWin graphics stack; announcement calls Wayland the "modern Linux graphics platform" | UnixWare 1.0 kernel has no DRM/KMS subsystem; the QEMU guest display is a patched ET4000/VBE X11R5 driver (`/usr/X/lib/libv256i.so.1`); no Mesa, EGL, GBM, libdrm | **Missing** |
| 6 | **libinput + evdev + libxkbcommon + udev (input/device discovery)** | KWin Wayland input stack; udev part of Linux device model | SVR4.2 has USL input drivers (PS/2), a static `/dev`, no udev, no evdev, no libinput, no libxkbcommon | **Missing** |
| 7 | **D-Bus** (session + system bus, KDE/Qt IPC) | Plasma 6 packaging notes; KF6 depends on QtDBus | Not present in SVR4.2; no D-Bus daemon or QtDBus. (D-Bus is plain C and could be ported in principle, but it is not in the base and needs pthreads) | **Missing** |
| 8 | **logind-class session/seat manager** (systemd-logind or elogind) | KWin/Plasma session management | None. SVR4 has SysV init, `getty`/`login`, no seat manager. systemd/elogind are Linux-specific | **Missing** |
| 9 | **glibc-class libc + ld.so** (NSS, iconv, locale, `snprintf`, `gettext`, dlopen, `pthread`, `epoll`, `inotify`, futex) | Qt 6 / KF6 runtime | USL SVR4.2 libc: no `snprintf`/`vsnprintf` in the base (stage 3 added a `libcompat.so` shim), no `setenv`, no `gettext`, no pthreads, no `inotify`/`epoll`/futex; dynamic linker is SVR4 `rtld` | **Missing** |
| 10 | **POSIX threads (pthreads)** | Qt 6 core, KF6, KWin, PipeWire | UnixWare 1.0 has no pthread headers/lib (`/usr/include` and `/usr/lib` have none; verified in guest) | **Missing** |
| 11 | **PipeWire / PulseAudio** (audio, screen capture portal) | Plasma 6 packaging notes | Not present; guest has no audio stack | **Missing** |
| 12 | **64-bit x86-64 platform** | Plasma 6 is shipped and tested on 64-bit distros; Qt 6 is not supported on SVR4 ABI | SVR4.2 is i386 only (32-bit); ReUnix IA-32 rule; no x86-64 kernel or 64-bit libc | **Missing** |
| 13 | **Memory/CPU/GPU minimums** (~2 GiB RAM practical, modern OpenGL 2.0/ES 2.0 GPU, multi-GB disk) | KDE Plasma 6 targets "modern Linux" desktops (announcement); Plasma 6 packages and runtime need GB-class RAM | Guest is 64 MiB RAM (user-space allocation max observed ~25 MiB), 453 MiB root filesystem, emulated VGA with 256-colour X11R5 driver, no GPU | **Missing by ~30× RAM and no GPU** |
| 14 | **X11 fallback stack** (libxcb, XCB protocol headers, Xfixes, Xrandr, Xrender, XKB) | Qt 6 XCB platform plugin | SVR4.2 ships X11R5 only; no libxcb, no Xfixes/Xrandr; Qt 6's xcb plugin requires XCB | **Missing** |
| 15 | **PAM / polkit / accounts** for lock screen and privileged helpers | Plasma 6 packaging notes (lock screen PAM config) | SVR4 PAM not present in the UnixWare 1.0 guest; no polkit | **Missing** |

**Conclusion for Plasma 6:** every layer from the C++ compiler up to the compositor is absent on
AT&T SVR4.2. There is no partial Plasma 6 progress to report, and none is claimed: Plasma 6 cannot
be built or run on this OS base without replacing the base with Linux.

## Stage 5 attempt on UnixWare 1.0 (newest KDE that could plausibly build)

Work is done in a private copy of the UnixWare 1.0 image
(`~/.capy/work/sysv/stage5/uxdir/unixware10.qcow2`, separate QEMU ports) so the stage 3/4 threads are
untouched. Media and build payloads stay outside the repository.

### Qt 2.3.1 + KDE 2.2.2 (primary KDE 2 candidate)

- Sources fetched from `https://download.qt.io/new_archive/qt/2/qt-x11-2.3.1.tar.gz`,
  `https://download.kde.org/Attic/2.2.2/src/kdelibs-2.2.2.tar.bz2` and `.../kdebase-2.2.2.tar.bz2`
  (SHA-256 values in `tools/sysv/README.md` and `tools/sysv/stage5-fetch.sh`).
- `./configure -platform unixware-g++ -shared -gif -no-opengl -no-thread -no-xft -system-jpeg
  -qt-zlib -qt-libpng` completed on the guest (Qt Free Edition licence accepted):
  `Thread support no`, `GIF yes`, `MNG no`, `JPEG yes`, `NAS no`, `Session management no`,
  `Xft no`.
- Build fixes needed so far:
  1. Qt's generated CJK codec tables (`tools/qbig5codec.cpp`, `qjpunicode.cpp`, `qgbkcodec.cpp`,
     `qeuckrcodec.cpp`, ...) exhaust g++ 2.95.3 virtual memory in the 64 MiB guest even at `-O0`.
     Fix for the attempt: stub the nine CJK/legacy codec sources and build with `-DQT_NO_CODECS`,
     with two missing `#ifndef QT_NO_CODECS` guards in `kernel/qfont_x11.cpp`.
  2. `kernel/qapplication_x11.cpp` needs `#include <sys/filio.h>` for `FIONREAD` on SVR4.2.
  3. `kernel/qpsprinter.cpp` needs `-O0` (at `-O1` g++ 2.95.3 hits `virtual memory exhausted`).
  4. `kernel/qjpegio.cpp` needs `-I/work/kde/include`; the KDE 1.1.2 `jconfig.h` includes a missing
     `config.h`, commented out for the guest build.
- **Outcome: all library translation units compile, final link fails on memory.**
  - The Qt Free Edition configure summary recorded `Thread support no`, `GIF yes`, `MNG no`,
    `JPEG yes`, `NAS sound no`, `Session management no`, `Xft support no`; `moc` built (534 KB).
  - With the fixes above, the whole `sub-src` module set (kernel, tools, widgets, dialogs,
    iconview, workspace, canvas, table, xml, bundled zlib and libpng) compiled at `-O0
    -DQT_NO_CODECS`.
  - The Makefile link recipe failed with `gmake[1]: execve: /bin/sh: Arg list too long`
    (SVR4 argument-size limit on the ~hundreds-of-objects link line). Linking from an `ar`
    archive (`libqt.a`, 13,683,518 bytes) instead failed with
    `/opt/gcc295/bin/ld: failed to set dynamic section sizes: Memory exhausted`.
  - A malloc probe in the guest (QEMU `-m 192`) reaches only ~25 MB before failing, i.e. the
    UnixWare 1.0 kernel uses a 64 MB memory ceiling regardless of the QEMU RAM size. With the
    final link blocked by that ceiling, `kdelibs 2.2.2` (39 MB source, aRts included) was not
    attempted: KDE 2.2.2 also requires aRts/pthreads, which SVR4.2 does not provide.
  - Raw excerpts: `docs/evidence/sysv-kde-eval/unixware10-qt2-attempt.txt`.

### Qt 3.3.8 + KDE 3.5.10 (primary KDE 3 candidate)

- Sources fetched from `https://download.qt.io/archive/qt/3/qt-x11-free-3.3.8.tar.bz2`,
  `https://download.kde.org/Attic/3.5.10/src/kdelibs-3.5.10.tar.bz2` and `kdebase-3.5.10.tar.bz2`.
- **Outcome: blocked while building qmake, before Qt itself.** Qt 3.3.8 has a `unixware-g++`
  mkspec and configures with `-platform unixware-g++ -shared -no-xft -no-thread -qt-gif -no-sm
  -no-xkb -no-xcursor -no-xrandr -no-xrender -no-xinerama -no-tablet -disable-opengl
  -disable-network`. The Qt Open Source Edition licence was accepted, then the configure script
  builds qmake and aborts with:

  ```
  generators/unix/unixmake2.cpp: In method `void UnixMakefileGenerator::writeMakeParts(QTextStream &)':
  generators/unix/unixmake2.cpp:990: virtual memory exhausted
  gmake: *** [unixmake2.o] Error 1
  qmake failed to build. Aborting.
  ```

  This is the same 64 MiB SVR4.2 guest memory wall. Beyond memory, KDE 3.5 needs pthreads
  (`libthread`/`libpthread` is absent on UnixWare 1.0) and an X11R6-era font/graphics stack
  (Xft/fontconfig/freetype/XRender) that SVR4.2 X11R5 does not ship. Raw excerpts:
  `docs/evidence/sysv-kde-eval/unixware10-qt3-attempt.txt`.

## Other AT&T-lineage systems considered (not used; scope note)

| System | Lineage | KDE availability | Media obtainable? | Verdict |
|---|---|---|---|---|
| **UnixWare 7 / Open UNIX 8 (SVR5)** | Descends from SVR4.2 (UnixWare 2.x) merged with NCR MP-RAS; AT&T System V lineage | SCO Skunkware UW7 packages only **KDE 1.1.2** (`kde-1.1.2.pkg`, `qtfree-1.44.pkg`, `xpm-3.4k.pkg` — <https://skunkware.dev/skunkware/uw7/x11/winman/kde/>); no KDE 2/3 packages | UnixWare 7.1.4 evaluation ISO on archive.org (4.0 GB, <https://archive.org/details/SCO-UnixWare-7.1.4>) and SCO downloads; proprietary SCO licence; not installed here | Would not raise the KDE ceiling beyond KDE 1.1.2 using vendor packages; SVR5 still has no modern graphics/device stack for KDE 4+ |
| **SCO OpenServer 6 (SVR5)** | SVR5 / UnixWare 7 base with OpenServer personality; AT&T System V lineage | Ships **KDE 3.5** as the optional desktop (<https://www.sco.com/products/openserver6/quickfacts6a.html>) — the newest KDE ever shipped on an AT&T-lineage OS by its vendor | Proprietary SCO media, licence required; not obtained | Would be the historical ceiling candidate (KDE 3.5) if SCO media and licence were available; still not Plasma 4/5/6 |
| **SCO OpenServer 5.0.7 (SVR3.2/Xenix lineage)** | AT&T System V Release 3.2 merged with Xenix | Update Pack 3 release notes list ProDVD, Foomatic/hpijs and PostgreSQL changes; they contain no KDE package (<https://ftp.sco.com/openserver5/507/scoupdate/up3/osr507up3.html>). OpenServer 5.0.7 has no vendor KDE 3.5 desktop. Media exists on archive.org (<https://archive.org/details/OpenServer5.0.7Hw10Jun051800>) | Proprietary SCO licence | Not a path to newer KDE; SVR3.2 lacks ELF/pthreads/X11R6-era stack |

Note: the brief's premise that "SCO Update Pack 3 shipped KDE 3.5" is not supported by SCO's own
Update Pack 3 release notes; the KDE 3.5 desktop belongs to **SCO OpenServer 6**, which is SVR5-based
(UnixWare 7 family), not SVR3.2.

## Sources

- KDE MegaRelease 6: <https://kde.org/announcements/megarelease/6/>
- Plasma 6.0 packaging release notes (Qt 6.6 required): <https://community.kde.org/Plasma/Plasma_6.0_Release_notes>
- KDE Frameworks policies (C++ standard, CMake, Qt 6): <https://community.kde.org/Frameworks/Policies>
- Qt 6 C++17 requirement: <https://doc.qt.io/qt-6/cmake-get-started.html>
- KDE 2.2.2 build requirements (Qt 2.3.1, gcc 2.95.x, libxml2 ≥ 2.3.13): <https://techbase.kde.org/Getting_Started/Build/Historic/KDE_2.2.2>
- KDE 3.5 build requirements (Qt 3.3.2+, gcc 2.95.x/gcc 3.x, libxml2): <https://techbase.kde.org/Getting_Started/Build/Historic/KDE_3.5>
- Qt 2.3.1: <https://download.qt.io/new_archive/qt/2/qt-x11-2.3.1.tar.gz> (SHA-256 `5837a6530edbd135f4ca06abd1922851a3fbda7111fd5b5ca184ca24541a391a`)
- KDE 2.2.2 sources: <https://download.kde.org/Attic/2.2.2/src/> (`kdelibs-2.2.2.tar.bz2` SHA-256 `9a30a3ee8c4b8f2440ca53e434ea1b185716581a7ac24d63bb01e21b47ef0dc5`, `kdebase-2.2.2.tar.bz2` SHA-256 `37d6e52513b89ed72823f66474e054d294699a6b3397c1d50ed768e1e3548452`)
- Qt 3.3.8: <https://download.qt.io/archive/qt/3/qt-x11-free-3.3.8.tar.bz2> (SHA-256 `e8c3f703d00a4e2ab9ba63fd474caa8a9d0aa3d7f1d5451dd162bec9d778a449`)
- KDE 3.5.10 sources: <https://download.kde.org/Attic/3.5.10/src/> (`kdelibs-3.5.10.tar.bz2` SHA-256 `617e9cb01c70ed4c1b554b373f55deffbd0e12e2cdfeacd7b3d9409372285c72`, `kdebase-3.5.10.tar.bz2` SHA-256 `77aa9d8f28c532f2e7a5157a7f4ba8df1001f00fa1cb72cb70b388b3d0e16b61`)
- Skunkware UnixWare 7 KDE packages: <https://skunkware.dev/skunkware/uw7/x11/winman/kde/>
- SCO OpenServer 6 KDE: <https://www.sco.com/products/openserver6/quickfacts6a.html>
- SCO OpenServer 5.0.7 Update Pack 3 notes: <https://ftp.sco.com/openserver5/507/scoupdate/up3/osr507up3.html>
- UnixWare 7.1.4 media reference: <https://archive.org/details/SCO-UnixWare-7.1.4>
- SCO OpenServer 5.0.7 media reference: <https://archive.org/details/OpenServer5.0.7Hw10Jun051800>

## Stage 7 — retry on the SVMMLIM-fixed guest (2026-12-25)

Stage 5 concluded that Qt 2.3.1 could not link and Qt 3.3.8 could not build `qmake`,
blaming the 64 MiB guest. Stage 4 then found the real cause of the same build failures
on `kfm`: the SVR4.2 kernel ships a **16 MiB per-process virtual-memory limit**
(`SVMMLIM`/`HVMMLIM` `0x1000000`), fixed with `idtune` + `idbuild -B`. Stage 7 retried
the newer-KDE work on a private copy of that fixed Stage 4 guest (g++ 2.95.3, Qt 1.44,
KDE 1.1.2, SVMMLIM/HVMMLIM `0x7FFFFFFF`, MAXUMEM 32768, MAXPMEM 16384, ARG_MAX 51200)
booted with 128 MiB.

**New verified results**

| Item | Stage 5 (16 MiB limit) | Stage 7 (SVMMLIM fixed) |
|---|---|---|
| Qt 2.3.1 configure + all objects | PASS (with codec stubs) | **PASS** |
| Qt 2.3.1 link `libqt.so.2.3.1` | FAIL `ld: failed to set dynamic section sizes: Memory exhausted` | **PASS** — `libqt.so.2.3.1` 8,700,426 bytes, archive link with GNU `ar`; `moc` (534,386 B) and `uic` (329,855 B, built at `-O0`) link against it |
| Qt 2.3.1 `QJpUnicodeConv` | stubbed out | restored and compiled (`qjpunicode.cpp`) |
| KDE 2.2.2 kdelibs configure | not attempted | **PASS** with `--disable-threading --without-ssl`, aRTS omitted from `subdirs` (aRTS/pthreads excluded) |
| KDE 2.2.2 kdelibs build | not attempted | **PARTIAL / BLOCKED** — dcop (`libDCOP`, `dcopserver`, `dcopclient`) and libltdl build; kdecore stops at `kextsock.cpp` (g++ exits 1 after warnings at `-O0` with no object — the guest's ~25 MB user-memory ceiling is still too small for that template-heavy TU) |
| Qt 3.3.8 `qmake` | FAIL `unixmake2.cpp:990: virtual memory exhausted` | **PASS** — configure completes and `qmake` builds |
| Qt 3.3.8 library objects | not reached | **PASS** — every library TU compiles at `-O0` |
| Qt 3.3.8 link `libqt.so.3.3.8` | not reached | **FAIL** — GNU `ld: failed to set dynamic section sizes: Memory exhausted` in the ~25 MB user-memory guest (not SVMMLIM) |
| KDE 3.5 | not attempted | not attempted (needs Qt 3 + pthreads/X11R6) |

**Guest memory reality.** A malloc probe on the 128 MiB guest still tops out at ~25 MB
per process with `ulimit -d unlimited; ulimit -v unlimited`, even with SVMMLIM unlimited.
The SVMMLIM fix removed the *virtual-address-space* wall (Qt 2.3.1 now links and qmake
runs), but real-memory-heavy compile/link units (kdelibs `kextsock.cpp`, Qt 3 `libqt.so`
link) still exceed the guest's usable memory. The kernel tunables were verified in the
guest (`idtune -g SVMMLIM` → `0x7FFFFFFF`, `MAXUMEM` 32768, `MAXPMEM` 16384).

**Hybrid apps.** The KDE 2 desktop entries and launchers were adapted for KDE 2
(`tools/sysv/hybrid/desktop-kde2/`: `.desktop` files, HYBRID/ORIGINAL/MODERN labels,
`konsole` terminal wrapper), reusing the existing C11 Xlib wrappers
(`reunix-ed`, `reunix-fm`, `reunix-apps`). They were **not deployed or screenshotted**
because no KDE 2 session was reached.

**Verdict.** The newest KDE verified to build **and run** on AT&T Unix remains **KDE 1.1.2**
on Qt 1.44. The newest Qt that builds, links and installs on AT&T Unix (UnixWare 1.0,
SVMMLIM fixed) is now **Qt 2.3.1** (with `moc`/`uic`). KDE 2.2.2 remains blocked by
per-process memory ceilings and by the X11R6/threads gap; Qt 3.3.8 gets as far as compiling
every library object but its final link still exceeds the guest's real memory.

Evidence: `docs/evidence/sysv-kde-eval/unixware10-stage7-qt2.txt`,
`unixware10-stage7-kdelibs2.txt`, `unixware10-stage7-qt3.txt`.
Scripts: `tools/sysv/stage7-fetch.sh`, `stage7-guest-qt2.sh`,
`stage7-guest-kdelibs2.sh`, `stage7-guest-qt3.sh`.

## Bounded memory-ceiling pass (QEMU -m 256 / -m 512, 2026-12-25)

After Stage 7, a bounded check tested whether the ~25 MB per-process user-memory
ceiling was only a QEMU RAM size / paging artifact:

| Guest RAM (-m) | idtune SVMMLIM | MAXUMEM | MAXPMEM | malloc probe (touch 1 MiB pages) |
|---|---|---|---|---|
| 128 MiB | 0x7FFFFFFF | 32768 | 16384 | max = 25 MB |
| 256 MiB | 0x7FFFFFFF | 32768 | 16384 | max = 25 MB |
| 512 MiB | 0x7FFFFFFF | 32768 | 16384 | max = 25 MB |

- `idtune -g MAXPMEM` prints `16384 0 0 16384` — the fourth field is the tunable
  maximum, i.e. the UnixWare 1.0 kernel caps physical memory at **16384 pages
  (64 MiB)**; adding QEMU RAM does not raise it.
- No swap utility is installed on the UnixWare 1.0 base image: `/sbin/swap`,
  `/usr/sbin/swap`, `/usr/bin/swap`, `/usr/etc/swap` and `/etc/init.d/swap*` do not
  exist (`/dev/swap` device node 47,2 exists but there is no tool to activate it).
- `kextsock.cpp` at `-O0` as a single-TU build exits 1 with only signedness warnings
  and no object file at both 256 MiB and 512 MiB (same failure as at 128 MiB).

**Conclusion:** the ~25 MiB usable-memory ceiling is a hard UnixWare 1.0 kernel limit
(64 MiB physical-memory cap + no swap), not a QEMU RAM setting. KDE 2 exploration
stops here: no KDE 2 desktop is reachable on this base; the newest KDE that builds
and runs on AT&T Unix remains KDE 1.1.2.
