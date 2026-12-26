# System V + real KDE track — Stages 1–6

- **Status:** Stages 1–4 complete (2026-12-25). Stage 2 booted AT&T SVR4.0 v2.1 and UnixWare 1.0 (SVR4.2-derived) in QEMU and verified C/C++/Xlib. Stage 3 bootstrapped g++ 2.95.3, built Qt 1.44 and the core KDE 1.1.2 desktop. Stage 4 fixed the `kfm` "virtual memory exhausted" build failure (the SVR4.2 kernel default 16 MiB SVMMLIM/HVMMLIM, not compiler RAM), built `kfm`, `kvt`, `kfind`, `kdm`/`kcheckpass`, `kedit`, `kcalc` and the mimetype database, and verified a live KDE 1.1.2 session (`kwm`, `kpanel`, `kfm`, `krootwm`, `kvt` on the AT&T Bourne shell, `kedit`, `kcalc`) with a one-command reproducible pipeline `tools/sysv/kde-desktop.sh`. Track proposed in ADR-006. No ReUnix product code, V7 kernel or V7 desktop change; all build media remains outside the repository.
- **Scope:** Establish whether an AT&T System V base can be booted and whether historical KDE 1.x / Qt 1.4x can run on it. This track is separate from the Research Unix V7 / IA-32 track and must not touch `os/kernel`, `gui/ude`, or any V7 branch.
- **Date:** 2026-12-25
- **Evidence basis:** Local inspection of shallow clones of the two source repositories, source inspection of Qt 1.44 and KDE 1.1.2, and QEMU boot attempts on the host (macOS arm64, QEMU installed, `qemu-system-i386` from Homebrew). All cloned/downloaded material lives outside the repository in `~/.capy/work/sysv/`. No restricted source was copied into this repository.

## Stage 2 — SVR4 build host in QEMU (2026-12-25)

**Outcome:** M0 is PASS on both bases. A full AT&T SVR4.0 v2.1 installation from ten 1.44 MB floppies boots to a login shell (`uname -a` = `svr4 svr4 4.0 2.1 i386 386/AT`); its Base System Package has no compiler or make. A SVR4.2-derived UnixWare 1.0 Personal Edition image (Univel 1992) boots to its X graphical login and a telnet shell, and provides USL `cc` (CCS 3.0), USL `make`, `gcc`/`g++` 2.5.8, GNU make 3.70 and X11R5/Xlib headers. M1 is PASS on UnixWare 1.0; M2 is PARTIAL: g++ 2.5.8 compiles templates + multiple inheritance and shared libraries, but is older than the g++ 2.95.3-class target, and missing libc shims/Xaw headers remain. Details and raw evidence below.

### 2.1 Base A — AT&T SVR4.0 v2.1 floppy installation in QEMU

- Host: macOS arm64 (Haseeb's MacBook Pro), QEMU 11.2.0 (`qemu-system-i386`), headless (`-display none -vga std`).
- Media: the ten raw base floppy images from archive.org item `att-unix-sysv-386-r4.0v2.1` (all outside the repo; hashes in `tools/sysv/README.md`).
- Disk: 496 MB qcow2. RAM: 64 MB (SVR4 boot probe caps at 64 MB).
- Automation: QEMU monitor over a Unix socket; floppies swapped with `change floppy0 <path>`, keyboard driven with `sendkey`, and screen read with `screendump` + OCR.
- Installer flow actually observed:
  1. Boot `base_01.img` → "Please insert the UNIX System Base System Package Floppy Disk 2 and then strike ENTER."
  2. Insert `base_02.img` → Enter → install-to-hard-disk warning (`y`) → new-installation confirmation (`y`) → default partitioning (`y`) → root file system `ufs` (Enter) → no optional slices (`n`) → layout confirmation (`y`) → surface analysis and mkfs → default slice sizes (`y`) → first-stage filesystem creation.
  3. Reset the VM (floppy ejected). The boot filesystem on the hard disk asks for the installation medium: `F` (floppy diskette). Insert `base_03.img` … `base_10.img`, pressing Enter after each swap. The installer shows "Installation is in progress -- do not remove the floppy disk." and then the next "Floppy Disk N of 10" prompt.
  4. After `base_10.img` it sets a root/install/service password (this scratch guest uses `root`), asks for a system name, rebuilds the kernel (`The UNIX Kernel has been rebuilt.`), and reports "The UNIX System installation process is now complete."
  5. Eject the floppy, reset/reboot, and the installed system reaches `Console Login:`. Login as `root` → `uname -a` prints `svr4 svr4 4.0 2.1 i386 386/AT`.
- Toolchain probe on the installed base:
  - `ls /usr/ccs` → `bin`; `ls /usr/ccs/bin` → empty.
  - `ls /usr/bin/cc /usr/bin/make /usr/ccs/bin/cc` → `No such file or directory` for all three.
  - **Conclusion:** the 2.1 base package alone is a working OS/boot host, but the C compiler and make are in the separate Standard C Development Environment (SCDE) package, which is not in the `att-unix-sysv-386-r4.0v2.1` item. The Intel SVR4 2.0 archive item (`https://archive.org/details/intel-unix-sv-r4-v2`) does list an `scde` floppy set and is the next place to get SCDE if the pure-AT&T base path is preferred.

Evidence: [installer partition prompt](evidence/sysv-kde-eval/svr4v21-installer-partition.png), [installer filesystem creation](evidence/sysv-kde-eval/svr4v21-installer-filesystems.png), [installer completion](evidence/sysv-kde-eval/svr4v21-installer-complete.png), [login shell](evidence/sysv-kde-eval/svr4v21-login.png), [uname](evidence/sysv-kde-eval/svr4v21-uname.png), [no compiler/make](evidence/sysv-kde-eval/svr4v21-no-compiler.png).

### 2.2 Base B — UnixWare 1.0 (SVR4.2-derived) build host

- Source: Tenox's portable UnixWare 1.0 image and LEMU fork, linked from https://virtuallyfun.com/2026/12/03/unixware-1-0-on-qemu-w-apps/ and hosted at https://files.42718.net/mirror/tenox/os/unixware/virt/unixware10x86-lemu.tar.lz (74 MB; SHA-256 `8ea39ed5fea30f0d9e3669fd9da95947c952114cbddf95813330ff721f2d6aab`). LEMU source: https://github.com/tenox7/lemu.
- Unpacked script's environment: `-M pc-i440fx-11.2 -cpu pentium -m 32`, 1280x1024 Bochs VBE VGA, WD8003E Ethernet, IDE disk (`cmd-during-drq=on`; LEMU extension required by the UnixWare 1.0 IDE driver). The disk image (`unixware10.qcow2`) is 189 MB, SHA-256 `fb44eabfb88eabdc245b761e25c6856ddb24b6ed35d75abf7db4e84cd34afc36`. It is a scratch download under `~/.capy/work/sysv/unixware10/` and is not in this repository.
- Boot result: boots to the UnixWare X desktop login ("Welcome to uxw. Please enter your Login ID and Password."), headless screendump recorded. The image also runs telnetd on the WD8003E interface; QEMU user networking forwards host `127.0.0.1:25023` to guest `192.168.1.112:23`, giving a text shell (`user`/`user`, then `su -` with `root`/`root`).
- `uname -a` → `UNIX_SV uxw 4.2 1 i386 386/AT`.
- Pre-installed toolchain: USL `cc` = Optimizing C Compilation System (CCS) 3.0 02/14/95, USL `make`, `gcc`/`g++` 2.5.8 (`/opt/bin`, from the Walnut Creek "Sys V r4" CD per the kit README), GNU make 3.70 (`gmake`), gdb 4.11, bison, flex, perl 4.036, Emacs 19.22.
- X11: `/usr/X/include/X11` has 45 entries including `Xlib.h`, `Xutil.h`, `Xatom.h`, `Xlocale.h`, `Intrinsic.h`, `Shell.h`, `StringDefs.h`, `Xdmcp.h`, `Xcms.h` (X11 headers from the UnixWare 2.0 SDK per the kit README). `/usr/X/lib` contains `libX11.so`, `libXt.so`, `libXaw.so`, `libXext.so`, `libXol.so`, `libXmu.so`, `libDt.so` and the VGA256 server driver.

### 2.3 Compiler and library probes (raw results)

Full transcript: [unixware10-toolchain.txt](evidence/sysv-kde-eval/unixware10-toolchain.txt).

| Probe | Command | Result |
|---|---|---|
| C, USL CCS | `/usr/ccs/bin/cc -o /tmp/h_cc /tmp/hello.c && /tmp/h_cc` | `hello from AT&T Unix C`; rc 0 |
| C, gcc 2.5.8 | `gcc -o /tmp/h_gcc /tmp/hello.c && /tmp/h_gcc` | `hello from AT&T Unix C`; rc 0 |
| C++, templates + multiple inheritance | `g++ -o /tmp/h_cpp /tmp/hello.cc && /tmp/h_cpp` | `hello from C++ templates+MI: max=7 sum=6`; rc 0 |
| C++ shared library | `g++ -fPIC -shared -o /tmp/libfoo.so.1 /tmp/foo.cc`; `gcc ... -L/tmp -lfoo`; `LD_LIBRARY_PATH=/tmp /tmp/use` | builds, links and runs: `shared: add2(4,5)=9` |
| Xlib compile/link | `/usr/ccs/bin/cc -I/usr/X/include -o /tmp/xprobe /tmp/xprobe.c -L/usr/X/lib -lX11 -lnsl -lsocket` | rc 0; runs: `Xlib header ok, XProtocolVersion=11` |
| libc `snprintf` / `setenv` | compile+link probe | **FAIL**: `Undefined symbol snprintf` and `setenv` from both USL `cc` and `gcc` |
| `X11/Xaw` headers | `ls /usr/X/include/X11/Xaw` | **Absent**; `/usr/X/lib/libXaw.so` is present. `X11/Xm` is also absent. |
| `libdl` / `dlopen` dev library | `ls /usr/lib/libdl*`; `gcc /tmp/dl.c -ldl` | **Absent** (`libdl.so` not found; link fails on `dlopen`/`dlsym`/`dlerror`) |

**What is missing for C++/Qt 1.44:**
1. A **g++ 2.95.3-class compiler** — g++ 2.5.8 (1993) compiles the basic templates/MI probe and shared libraries, but Qt 1.44's era expects gcc 2.7.2–2.95.3. GCC 2.95.3 source has been fetched for the Stage 3 bootstrap: `https://gcc.gnu.org/pub/gcc/releases/gcc-2.95.3/gcc-2.95.3.tar.gz`, SHA-256 `2a950e220c2f64c4abf781be3bb6d4c472ef8b3685873e77061788df85c6d5da` (kept outside the repo). A bootstrap attempt using the in-guest gcc 2.5.8 is the next step.
2. **libc shims** for `snprintf`/`vsnprintf` and `setenv`/`unsetenv` (Stage 1 already predicted both from the SVR4.2 source tree; the live UnixWare 1.0 libc confirms it). Prior art for these shims exists in the OpenCSW Solaris porting FAQ (https://wiki.opencsw.org/porting-faq) and in Qt/KDE's own configure checks.
3. **Xaw headers** (`X11/Xaw/...`) — `libXaw.so` exists but the headers are absent; they can be taken from the X11R5 source tree in `usl-svr42/common/X11R5` (text files only, kept outside the repo) or from an X11R5 source release. Xt, Xlib and the X11R5 libraries themselves are present.
4. **`dlopen` development support** — no `libdl.so`; determine whether UnixWare 1.0's dynamic loader exports `dlopen` from libc or whether a small `libdl`/`dlfcn` shim is needed before Qt/KDE shared-library plugins are attempted.
5. X11R5 itself is **verified present and buildable** for a basic Xlib client; the full vga16/vga256 server run under QEMU is still untested (it uses the kit's custom Bochs-VBE VGA256 driver and was seen only as the graphical login, which proves the X server starts).

### 2.4 Milestone status after Stage 2

| Milestone | Status | Evidence / caveat |
|---|---|---|
| **M0 — SVR4 boot** | **PASS** (both bases) | SVR4.0 v2.1 floppy install → login → `uname -a`; UnixWare 1.0 boots to graphical login and telnet shell. |
| **M1 — C compiler on SVR4** | **PASS on UnixWare 1.0**; BLOCKED on pure SVR4.0 base | `cc hello.c && ./a.out` prints the marker with USL CCS 3.0 and with gcc 2.5.8. Pure SVR4.0 v2.1 base lacks SCDE (`/usr/ccs/bin` empty). |
| **M2 — C++ toolchain** | **PARTIAL** | g++ 2.5.8 builds templates + multiple inheritance and a shared library; g++ 2.95.3-class compiler, libc shims, Xaw headers and dlopen support are still missing. |
| **M3 — X11R5 server** | **NOT STARTED** (X server visibly starts for the UnixWare login, but no X client run under it yet) | Xlib compile/link PASS; need to run `xclock`/`xdpyinfo` and capture a screendump. |
| **M4–M7** | NOT STARTED | Planned in Stage 1. |

**Next blocking item:** Stage 3 bootstrap of g++ 2.95.3-class inside the UnixWare 1.0 guest (starting from gcc 2.5.8) plus the libc shims and Xaw headers. If the g++ bootstrap fails after the two-attempt budget, fall back to evaluating the SCO Skunkware prebuilt Qt 1.44 / KDE 1.1.2 packages (http://skunkware.dev/skunkware/kde/, OSR5 and UnixWare 7 flavours) for feasibility evidence.

### 2.5 Stage 2 web research leads (verified URLs; media kept outside repo)

- Tenox UnixWare 1.0 on QEMU/LEMU: https://virtuallyfun.com/2026/12/03/unixware-1-0-on-qemu-w-apps/ and https://github.com/tenox7/lemu — gave us the working SVR4.2-host image with gcc/g++ 2.5.8.
- Self-hosting SVR4 i386 notes (floppy install technique, 496 MB qcow2, memory limit, source transfer via floppy `dd`): https://lisp-machine.org/self-hosting-unix-system-v-release-4-i386/.
- Qt 1.44 sources and platform support: https://github.com/KDE/qt1 — the release ships `configs/unixware-g++-shared` / `unixware-g++-static` (also visible in Slackware's qt_1_44 package file list, e.g. https://mirror1.sox.rs/slackware/slackware-4.0/contents/qt_1_44), confirming UnixWare g++ was a supported Qt 1.44 target.
- KDE 1.x/Qt on Solaris 2.6 with GCC 2.95.3: https://www.csc.kth.se/hacks/kde2solaris2-6.html (prior art for the gcc-2.95.3-era stack and non-Linux configure flags).
- SCO Skunkware prebuilt KDE 1.1.2/Qt 1.44: http://skunkware.dev/skunkware/kde/, http://skunkware.dev/skunkware/osr5/x11/winman/kde/, http://skunkware.dev/skunkware/uw7/x11/winman/kde/ (download fallback / binary evidence).
- setenv/unsetenv and snprintf portability shims: https://wiki.opencsw.org/porting-faq and the KDE configure notes at https://mail.kde.org/pipermail/kde-core-devel/2002-December/007286.html.
- Intel SVR4 2.0 archive with an SCDE floppy set: https://archive.org/details/intel-unix-sv-r4-v2.

### 2.6 Stage 2 media manifest (all outside repo)

Full SHA-256 list for the ten base floppies and the UnixWare kit is in [tools/sysv/README.md](../tools/sysv/README.md). Primary URLs:

- SVR4.0 v2.1 base floppies: `https://archive.org/download/att-unix-sysv-386-r4.0v2.1/RawImages/UNIX_SYSVr4v21_XX_base_XXof10.img` (base_01 SHA-256 `68d1a89e…9ffb3`; all ten hashes in `tools/sysv/README.md`).
- UnixWare 1.0 LEMU kit: `https://files.42718.net/mirror/tenox/os/unixware/virt/unixware10x86-lemu.tar.lz` SHA-256 `8ea39ed5fea30f0d9e3669fd9da95947c952114cbddf95813330ff721f2d6aab`; embedded `unixware10.qcow2` SHA-256 `fb44eabfb88eabdc245b761e25c6856ddb24b6ed35d75abf7db4e84cd34afc36`.
- GCC 2.95.3 source (Stage 3): `https://gcc.gnu.org/pub/gcc/releases/gcc-2.95.3/gcc-2.95.3.tar.gz` SHA-256 `2a950e220c2f64c4abf781be3bb6d4c472ef8b3685873e77061788df85c6d5da`.
- Qt 1.44 source already staged: `qt-1.44.tar.gz` SHA-256 `fb5851098a0ab0d6b1d2c18ef834453943bebda7169b583f0cdd4c41d139ff4d`.

No USL/AT&T media, source, or binaries are committed to this repository. The expired media server can be replaced without changing the protocol: place the files under `~/.capy/work/sysv/` and pass `REUNIX_SYSV_WORKDIR` to the helper scripts.

## Stage 3 — g++ 2.95.3, Qt 1.44 and KDE 1.1.2 in UnixWare 1.0 (2026-12-25)

**Outcome:** PASS for the historical C++ toolchain, Qt 1.44 and the core KDE 1.1.2 desktop (`kwm`, `kpanel`, `krootwm`, `kstart`, `kwmcom`). PARTIAL for the rest of KDE 1.1.2: `kfm` exhausts virtual memory while compiling `kfmgui.cpp`, and `kwmmodules`/`kwmsound` require `mediatool.h`/`kaudio.h` that the guest does not have. No ReUnix product code is touched; all build material lives in the scratch guest.

### 3.1 What was built inside the guest

- Guest: UnixWare 1.0 Personal Edition (SVR4.2-derived), QEMU 64 MB RAM, extra 2 GB scratch disk for `/work`, host TFTP server at `192.168.1.10`.
- **g++ 2.95.3** bootstrapped from `gcc-2.95.3.tar.gz` with the preinstalled `/opt/bin/gcc` 2.5.8, plus GNU binutils 2.9.1 (`as`, `ld`, `ar`, `nm`) built for the guest and installed under `/opt/gcc295`. C++ probe (`/opt/gcc295/bin/g++ -o s3 s3.cpp && ./s3`) prints `gcc295=42 mi=10,20`, rc 0. Full transcript: [unixware10-stage3-toolchain.txt](evidence/sysv-kde-eval/unixware10-stage3-toolchain.txt).
- **Guest-side compatibility shims** (outside the repository): `/usr/lib/libcompat.so` supplies `snprintf`/`vsnprintf`, `setenv`/`unsetenv`, `fnmatch`, `strcasecmp`, `mkstemp`, `uname`; `/usr/lib/libkshim.so` supplies C++-linkage `random`/`srandom`; GCC specs link both. `/usr/include` and GCC fixincludes were patched for SVR4.2 missing prototypes/macros (`S_ISLNK`, socket/select, signal, `utsname`, string/stdlib/unistd, X11 implicit-int headers, `Xos.h` `index` macro, X11R5 keysyms).
- **X11 headers and Xpm 3.0c**: Xaw/Xmu/shape/XShm/xpm headers from X11R5 installed under `/usr/X/include`; Xpm built from X11R5 `contrib/lib/xpm` into `/usr/X/lib/libXpm.so.4.0`.
- **Qt 1.44**: configured with the shipped `unixware-g++-shared` config (adapted for the installed X11 paths and `-lcompat`); `libqt.so.1.44` (2,303,418 bytes) and `moc` built. A Qt widget test compiles, links and runs on X display `:0`; screenshot: [unixware10-qt144-widget-test.png](evidence/sysv-kde-eval/unixware10-qt144-widget-test.png).
- **KDE 1.1.2**: `kdesupport` (libjpeg6a, giflib30), kdelibs core libraries (`libkdecore`, `libkdeui`, `libkhtmlw`, `libkfile`, `libkfm`, `libkimgio`, `libjscript`) and kdebase components (`kwm`, `kpanel`, `krootwm`, `kstart`, `kwmcom`, plus `applnk`/`pics`/`config`) built and installed under `/work/kde`. `kwm` + `kpanel` + `krootwm` launched on `:0` over a standalone X server; screenshot: [unixware10-kde112-desktop.png](evidence/sysv-kde-eval/unixware10-kde112-desktop.png).

### 3.2 Stage 3 milestone table

| Milestone | Status | Evidence / caveat |
|---|---|---|
| **M0 — boot UnixWare 1.0** | **PASS** | telnet shell login; `uname -a` = `UNIX_SV uxw 4.2 1 i386 386/AT` |
| **M1 — C/C++ baseline** | **PASS** | USL `cc`, `gcc`/`g++` 2.5.8, GNU make 3.70 |
| **M2 — g++ 2.95.3 bootstrap** | **PASS** | `/opt/gcc295/bin/g++` 2.95.3; template+MI probe `gcc295=42 mi=10,20`, rc 0 |
| **M3 — X11R5 compat + Xpm** | **PASS** | headers installed, `libXpm.so.4.0`, `libcompat.so`, `libkshim.so` |
| **M4 — Qt 1.44** | **PASS** | `libqt.so.1.44` + `moc`; widget test runs on `:0` |
| **M5 — KDE 1.1.2 libs** | **PARTIAL** | core kdelibs installed; `kab` and `kspell` skipped |
| **M6 — KDE 1.1.2 desktop** | **PASS** | `kwm` + `kpanel` + `krootwm` built and launched on `:0` |
| **M7 — full KDE 1.1.2 apps** | **NOT COMPLETE** | `kfm` fails `virtual memory exhausted` at `kfmgui.cpp` on the 32–64 MiB guest; `kwmmodules`/`kwmsound` need `mediatool.h`/`kaudio.h`; `kedit`/`kcalc` not built |

### 3.3 Commands and limits

- Host automation: `tools/sysv/stage3-fetch.sh` (download/verify media, stage X11 headers/Xpm, split large files for the 8 MiB-truncating LEMU TFTP server), then boot UnixWare 1.0 with `UNIXWARE_TFTP_DIR`, `UNIXWARE_EXTRA_DISK` and `UNIXWARE_RAM=64`.
- Guest scripts: `tools/sysv/stage3-guest-toolchain.sh` (headers/compat/Xpm/binutils/GCC 2.95.3), `tools/sysv/stage3-guest-qt.sh` (Qt 1.44 + widget test), `tools/sysv/stage3-guest-kde.sh` (kdesupport/kdelibs/kdebase + desktop launch).
- The UnixWare 1.0 kit's default `ulimit -f 8192` (8 MiB) truncates large objects/links; all scripts raise `ulimit -f 100000`.
- Host RAM is 64 MB for the guest; compiling `kfmgui.cpp` (kfm) still ends with `virtual memory exhausted`. A larger guest (if the UnixWare 1.0 kernel supports it) or building kfm separately is the next attempt for M7. `kwmmodules` needs KDE's `mediatool` (`mediatool.h`) and `kaudio.h` which are not in the minimal kdelibs build.
- Media manifest and SHA-256s are recorded in [tools/sysv/README.md](tools/sysv/README.md). No downloaded tarballs, USL/AT&T binaries or licence-restricted sources are committed.


## Stage 4 — complete KDE 1.1.2 desktop and one-command pipeline (2026-12-25)

**Outcome:** PASS for the KDE 1.1.2 desktop session and the missing applications; PARTIAL for the whole KDE 1.1.2 application set (kwmmodules/kwmsound and the remaining optional apps are still unbuilt). The stage-3 `kfm` failure was root-caused and fixed: the SVR4.2 kernel ships with a 16 MiB per-process virtual-memory limit (`SVMMLIM`/`HVMMLIM` = `0x1000000`, `MAXUMEM` = 2560 pages), so g++ ran out of *compiler* address space even with a 64–96 MiB guest. Raising the kernel tunables and rebuilding the kernel with `idbuild -B` let `kfmgui.cpp` compile normally.

### 4.1 Root cause and fix for `kfm`

- Stage-3 symptom: `g++ ... -c kfmgui.cpp` died with `/usr/X/include/X11/Xlib.h:984: virtual memory exhausted` on the 64 MiB guest.
- Diagnosis: `ulimit -d unlimited` and `ulimit -v unlimited` did not help; a test program could only allocate ~15 MiB. `getrlimit(RLIMIT_VMEM)` returned `16777216`, and the UnixWare kernel tunable `SVMMLIM`/`HVMMLIM` defaulted to `0x1000000` (16 MiB); `MAXUMEM` defaulted to 2560 pages.
- Fix (guest root):
  ```sh
  cd /etc/conf/bin
  ./idtune SVMMLIM 0x7FFFFFFF; ./idtune HVMMLIM 0x7FFFFFFF
  ./idtune SDATLIM 0x7FFFFFFF; ./idtune HDATLIM 0x7FFFFFFF
  ./idtune SSTKLIM 0x7FFFFFFF; ./idtune HSTKLIM 0x7FFFFFFF
  ./idtune MAXUMEM 32768; ./idtune MAXPMEM 16384; ./idtune ARG_MAX 51200
  ./idbuild -B      # "The UNIX Operating System kernel has been rebuilt."
  # reboot
  ```
  The guest RAM was tested at 64 MiB (Stage 3 default, failed), 96 MiB (pipeline default, works) and 128 MiB (boots and logs in, slower); the pipeline uses 96 MiB (`UNIXWARE_RAM=96`). With the rebuilt kernel `kfmgui.cpp` compiled cleanly and `kfm` linked to 3,155,528 bytes.
- `tools/sysv/stage4-guest-prep.sh` performs this check idempotently and returns exit code 42 with `STAGE4_REBOOT_NEEDED` when a reboot is required.

### 4.2 Built components (Stage 4)

Raw verification transcript: [unixware10-stage4-apps.txt](evidence/sysv-kde-eval/unixware10-stage4-apps.txt).

| Component | Status | Evidence |
|---|---|---|
| `kfm` (file manager/desktop icons) | **PASS** | binary built and launched; desktop icons render; directory window shows `Working...` in the evidence capture (see 4.5 note) |
| `kvt` (terminal) | **PASS** | built and launched; window displays SVR4 `uname -a` and the AT&T Bourne shell output |
| `kfind` | **PASS** | built (1,373,516 bytes) and installed |
| `kdm` + `kcheckpass` | **PASS (built)** | built after libXau, `__thr_errno`/`killpg` shims; config remains xdm-compatible, not used as the session login in the demo |
| `kedit` | **PASS** | built after adding `kspell`; opened `Desktop/WELCOME.txt` in the session |
| `kcalc` | **PASS** | built and launched; visible in session screenshot |
| KDE `mimetypes` database | **PASS** | installed under `/work/kde/share/mimelnk/{application,audio,image,inode,text,video,magic}`; removes KFM's "Could not find mime type application/octet-stream" popup |
| `kspell` (kdelibs) | **PASS** | built and installed (`kspell.h`, `ksconfig.h`) |
| `libXau` (X11R5 `lib/Xau`) | **PASS** | built from MIT X11R5 source into `/usr/X/lib/libXau.so.6` / `.so` |
| `kwmmodules` / `kwmsound` | **FAIL (not built)** | need KDE's `mediatool.h`/`kaudio.h` not built by the minimal kdelibs build; documented as a remaining gap |

### 4.3 Session evidence

- [KDE 1.1.2 session screenshot](evidence/sysv-kde-eval/unixware10-kde112-stage4-session.png): full 1280×1024 KDE 1.1.2 desktop showing the kpanel (bottom), kfm desktop icons labelled `MODERN`/`HYBRID`/`ORIGINAL`, two kfm windows, the `kcalc` shell, `kedit` editing `WELCOME.txt`, and a `kvt` terminal displaying `UNIX_SV uxw 4.2 1 i386 386/AT` and the AT&T Bourne shell prompt.
- [Earlier KDE 1.1.2 desktop screenshot](evidence/sysv-kde-eval/unixware10-kde112-stage4-desktop.png): kpanel + kvt + kedit without the kfm windows.
- [Application and kernel verification transcript](evidence/sysv-kde-eval/unixware10-stage4-apps.txt).
- Hybrid app rule: desktop entries are labelled `MODERN` (KDE apps), `HYBRID` (KDE kvt driving the AT&T Bourne shell) and `ORIGINAL` (AT&T Unix xterm); see the desktop folder listing in the transcript.

### 4.4 One-command pipeline

```
tools/sysv/kde-desktop.sh
```

- **Stages:** `stage4-fetch.sh` (fetch/verify all media, stage X11 headers/Xpm/Xau/kdeutils and guest scripts into the LEMU TFTP root) → boot UnixWare 1.0 in QEMU with 96 MiB (`run-unixware10.sh`) → log in over the guest telnet port → run `stage4-guest-all.sh` (idempotently runs the missing Stage 3 toolchain/Qt/KDE scripts and `stage4-guest-prep.sh` + `stage4-guest-apps.sh`) → launch `stage4-guest-session.sh` (X on `:0`, kwm/kpanel/kfm/krootwm/kvt/kedit/kcalc) → `screendump` via the QEMU monitor → convert PPM to PNG → save under `docs/evidence/sysv-kde-eval/unixware10-kde112-stage4-session.png` → quit QEMU unless `KEEP_QEMU=1`.
- **Idempotent:** each build step checks for its installed binary/header; re-running on a built guest only boots, verifies, starts the session and captures a new screenshot. The script reuses an already-running QEMU monitor if present.
- **Verified runs:** on the prepared guest (reusing QEMU) the pipeline completed in **68 s**; a cold boot of QEMU through boot → stage4 setup → session → screendump → quit completed in **126 s** and produced the session screenshot above.
- **From scratch:** a pristine UnixWare 1.0 LEMU image would run the Stage 3 g++ 2.95.3 bootstrap, binutils, Qt 1.44 and KDE 1.1.2 builds first (roughly 2–4 hours in QEMU on this Mac, based on the Stage 3 timings); Stage 4's own build steps took about 1.5 h in this session including the kernel rebuild.
- **Keep-alive requirement:** UnixWare's telnet login shell forwards SIGHUP to foreground children when the connection closes; the pipeline holds its telnet connection open while starting the session and taking the screendump.

### 4.5 Failures and workarounds recorded in Stage 4

| Failure | Cause | Workaround |
|---|---|---|
| `g++ -c kfmgui.cpp` → `virtual memory exhausted` | SVR4.2 kernel `SVMMLIM`/`HVMMLIM` default 16 MiB per-process address space | `idtune` + `idbuild -B`, reboot, 96 MiB guest RAM (`stage4-guest-prep.sh`) |
| `kvt/main.C`: implicit `seteuid` | UnixWare SDK header lacked prototypes | append `seteuid`/`setegid`/`setreuid`/`setregid` prototypes to `unistd.h` and GCC fixinclude copy |
| `kfind` compile "linker input file unused" | `PATH=...:$PATH` in old sh did not export, so old g++ 2.5.8 was picked for `.cpp` | export `PATH` on its own line, use `/opt/gcc295/bin` |
| `kdm/reset.c` parse errors in `string.h` bcopy prototypes | C parser (not C++) saw ANSI bcopy prototypes from the GCC fixinclude header | remove bare prototypes and re-add them inside `__cplusplus` guards |
| `kspell.cpp`: implicit `index(...)` | restored GCC 2.5.8 `string.h` lacked `index`/`rindex` | append `index`/`rindex` prototypes under `__cplusplus` guards |
| kdm link `-lXau` missing | UnixWare 1.0 ships X11R5 libs without libXau | build X11R5 `lib/Xau` into `/usr/X/lib/libXau.so.6` |
| kdm link `__thr_errno`, `killpg` undefined | `/usr/ccs/lib/libm.a(merr.o)` references `__thr_errno`; `session.c` uses `killpg` | add both shims to `libcompat.so` |
| `libcompat.so: file truncated` | GCC specs link `-lcompat` on every link, including the one overwriting it | link to `/tmp/libcompat.new.so` and copy over after |
| KFM Error "Could not find mime type application/octet-stream" | `kdebase/mimetypes` was not built/installed in Stage 3 | build and install `mimetypes` (six categories + magic) |
| KDE session/X dies when telnet closes | SIGHUP to foreground process group on UnixWare | keep the telnet connection open until the screendump is taken |
| `kvt -e` shell errors (`T: Not found`) | `&` in the echo string broke the command passed to sh | use "AT and T" text or quote safely |
| long telnet line hangs shell at `>` prompt | UnixWare pty line discipline limit on one line | send tftp commands line-by-line over an interactive tftp session |
| guest `tar` rejects ustar archive | BSD tar in UnixWare 1.0 rejects `./` ustar members | stage guest scripts as individual TFTP files |
| guest scripts fail with `$(...)`/`${var%%}` | `/bin/sh` is Bourne shell, not POSIX | use backticks and explicit variable handling |

### 4.6 Final milestone table (M0–M7)

| Milestone | Status | Evidence / caveat |
|---|---|---|
| **M0 — SVR4 boot in QEMU** | **PASS** | AT&T SVR4.0 v2.1 floppy install → login; UnixWare 1.0 boots to X login and telnet shell (`UNIX_SV uxw 4.2 1 i386 386/AT`) |
| **M1 — C/C++ baseline** | **PASS on UnixWare 1.0** (BLOCKED on pure SVR4.0 base without SCDE) | USL CCS 3.0 `cc`, gcc/g++ 2.5.8, GNU make 3.70 |
| **M2 — g++ 2.95.3 bootstrap** | **PASS** | `/opt/gcc295/bin/g++` 2.95.3 + GNU binutils 2.9.1; template/MI probe passes |
| **M3 — X11R5 compat, Xpm, Xau** | **PASS** | Xaw/Xmu/shape/XShm headers, `libXpm.so.4.0`, `libXau.so.6` |
| **M4 — Qt 1.44** | **PASS** | `libqt.so.1.44` (2,303,418 B) + `moc`; Qt widget test runs on `:0` |
| **M5 — KDE 1.1.2 libraries** | **PARTIAL** | kdecore/kdeui/kfile/kfm/khtmlw/kimgio/jscript/kspell built; `kab` remains skipped |
| **M6 — KDE 1.1.2 desktop session** | **PASS** | kpanel + kwm + krootwm + kfm + kvt + kedit + kcalc session screenshot captured |
| **M7 — full KDE 1.1.2 app set** | **PARTIAL** | kfm, kvt, kfind, kdm/kcheckpass, kedit, kcalc built and launched; kwmmodules/kwmsound need mediatool/kaudio headers; kcontrol/konsole/kscreensaver not built |

**Bottom line after Stage 4:** a real, usable KDE 1.1.2 session is demonstrated on AT&T UnixWare 1.0 (SVR4.2-derived) in QEMU with the main desktop shell and apps, reproduced by `tools/sysv/kde-desktop.sh`. Remaining M5/M7 gaps are optional application modules rather than session blockers.

---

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
   - approval to proceed with the SVR4.0 v2.1 + SCDE bootstrap path as the staging host; the `att-unix-sysv-386-r4.0v2.1` item has no SCDE floppies, so SCDE would come from the Intel SVR4 2.0 item (`https://archive.org/details/intel-unix-sv-r4-v2`) or be built from the `usl-svr42` source tree.
   - The Stage 2 base actually used for toolchain work is the UnixWare 1.0 image (SVR4.2-derived) from Tenox's LEMU kit; it already includes USL cc, gcc/g++ 2.5.8 and X11R5.
3. Optional: a Linux machine for faster source staging and cross-checks once the SVR4 guest is installed.

## Appendix — commands and paths

- Source clones (outside repo): `~/.capy/work/sysv/usl-svr42`, `~/.capy/work/sysv/svr4-src`.
- Qt 1.44 and KDE 1.1.2 analysis copies (outside repo): `~/.capy/work/sysv/qt144`, `~/.capy/work/sysv/kde1-kdebase`, `~/.capy/work/sysv/kde1-kdelibs`.
- Boot media and screenshots (outside repo): `~/.capy/work/sysv/boot/`.
- Stage 2 media (outside repo): `~/.capy/work/sysv/svr4v21/` (base_01..10.img), `~/.capy/work/sysv/vm/svr4.qcow2` (installed SVR4.0 v2.1 disk), `~/.capy/work/sysv/unixware10/unixware10x86-lemu/` (UnixWare 1.0 LEMU kit and qcow2).
- Stage 2 QEMU helpers (committed): `tools/sysv/run-svr4v21.sh`, `tools/sysv/run-unixware10.sh`, `tools/sysv/monitor.sh`, `tools/sysv/README.md` (media URLs + SHA-256 manifest).
- Stage 2 evidence: `docs/evidence/sysv-kde-eval/*.png` and `docs/evidence/sysv-kde-eval/unixware10-toolchain.txt`. The Stage 1 helper `~/.capy/work/sysv/qemu_boot_test.py` remains only as scratch.
- No SVR4 source or USL media was committed in Stages 1–3; evidence under `docs/evidence/sysv-kde-eval/` contains only screenshots and text transcripts of QEMU captures. Stage 4 adds only the `vendor/sysv/usl-svr42` submodule pointer (`fe51183e`) and text documentation; no USL source file is copied into ReUnix history.

---

## Stage 4 — SVR4.2 source integration (2026-12-25)

- The fork `haseeb-heaven/usl-svr42` is integrated as the git submodule
  `vendor/sysv/usl-svr42` pinned at `fe51183e3855ff974c1d0ecd38b8e9e00896ca36`; the USL/AT&T
  licensing caveat is recorded in [SYSV_SOURCE_MANIFEST.md](SYSV_SOURCE_MANIFEST.md).
- The directory map and the module-level buildability probe are in
  [SYSV_SOURCE_MAP.md](SYSV_SOURCE_MAP.md) and
  [sysv-source-build-probe.txt](evidence/sysv-kde-eval/sysv-source-build-probe.txt):
  libc modules and kernel modules compile in the UnixWare 1.0 guest with gcc 2.95.3
  (kernel requires `-D__STDC__=0`) or USL `cc -Xt`; the tree's own `unix.mk` stops at
  `i386make: Not found` because the SVR4.2 `i386`-prefixed cross-toolchain is not in the image.
- The path to a source-rebuilt SVR4.2 kernel and the first milestone R1 are defined in
  [SYSV_REBUILD_PATH.md](SYSV_REBUILD_PATH.md).

---

## Stage 6 — C-DE alternative track: GTK 1.2 + Xfce 3.8.18 (2026-12-25)

**Outcome:** the pure-C desktop alternative to the C++ KDE 1.1.2 stack is proven on the same
UnixWare 1.0 (SVR4.2) guest. MATE-first was attempted and **blocked** (earliest MATE 1.2 needs
GTK+ ≥ 2.18 / GLib ≥ 2.19 plus GIO/mateconf/cairo/XRandR; glib 2.6.6 configure stops at missing
`iconv`; X11R5 has no Xft/Xrender/Xrandr). The fallback **glib 1.2.10 + GTK+ 1.2.10 +
libXpm 3.5.10 + Xfce 3.8.18** built and ran: Xfwm window manager, Xfce panel, Xftree, xterm, in QEMU.

- Ceiling on this base: GTK+ 1.2-era Xfce 3.8.18 (last Xfce 3.x, 2002). MATE/LXDE/Xfce 4 need GTK 2.
- New libc shims for Xfce (in `libcompat.so`): `setitimer`/`getitimer`, `getdtablesize`,
  `glob`/`globfree`, `environ`; Xfce needs Xpm ≥ 3.4 API (`XpmReadFileToXpmImage`), so libXpm 3.5.10
  is built into `/usr/X`.
- Scripts: `tools/sysv/stage6-fetch.sh`, `stage6-guest-cde.sh`, `stage6-compat6.c`,
  `stage6-cde-session.sh`, `run-cde-session.sh`.
- Evidence: [unixware10-xfce38-gtk12-desktop.png](evidence/sysv-cde-eval/unixware10-xfce38-gtk12-desktop.png),
  [requirements-unixware10.txt](evidence/sysv-cde-eval/requirements-unixware10.txt),
  [mate-first-blockers.txt](evidence/sysv-cde-eval/mate-first-blockers.txt),
  [xfce-build-versions.txt](evidence/sysv-cde-eval/xfce-build-versions.txt).
- Full evaluation: [C_DESKTOP_EVALUATION.md](C_DESKTOP_EVALUATION.md).

No USL/AT&T source or binaries were committed; the desktop is third-party pure-C upstream code
built inside the scratch guest.

---

## Stage 5 — KDE 2.x / 3.x ceiling on UnixWare 1.0 (2026-12-25)

**Outcome:** KDE 1.1.2 on Qt 1.44 (Stage 3) remains the newest KDE that builds and runs on AT&T
Unix (UnixWare 1.0 / SVR4.2, i386). The next generations were attempted in a private copy of the
UnixWare 1.0 image on separate QEMU ports (Stage 3/4 work untouched). Full analysis and the
Plasma 6 requirement-by-requirement verdict are in [docs/KDE_CEILING.md](KDE_CEILING.md).

- **Qt 2.3.1 / KDE 2.2.2:** Qt 2.3.1 configures on SVR4.2 with the `unixware-g++` config
  (`Thread support no`, `Xft no`, `JPEG yes`, `GIF yes`) and all its library translation units
  compile at `-O0 -DQT_NO_CODECS` after guest-side fixes (stub the CJK codec tables; `<sys/filio.h>`
  for `FIONREAD`; `res_init` prototype; qpsprinter at `-O0`; jpeg include path). The final
  `libqt.so.2.3.1` link fails: the Makefile recipe hits `execve: /bin/sh: Arg list too long`, and an
  archive-based link fails with `/opt/gcc295/bin/ld: failed to set dynamic section sizes: Memory
  exhausted`. The UnixWare 1.0 guest has a 64 MiB memory ceiling (~25 MiB allocatable user space
  even with QEMU `-m 192`). KDE 2.2.2 was therefore not built; it also embeds aRTS which needs
  pthreads, absent on SVR4.2.
- **Qt 3.3.8 / KDE 3.5.10:** Qt 3.3.8 has a `unixware-g++` mkspec and accepts the Open Source
  licence, but building its own `qmake` aborts with `generators/unix/unixmake2.cpp:990: virtual
  memory exhausted` in the 64 MiB guest. KDE 3.5 additionally needs pthreads and an
  X11R6-era Xft/fontconfig/freetype/XRender stack that the SVR4.2 X11R5 base does not have.
- **Scripts (new, stage-5 only):** `tools/sysv/stage5-fetch.sh` (downloads/verifies Qt 2.3.1,
  KDE 2.2.2, Qt 3.3.8, KDE 3.5.10 and stages split TFTP parts),
  `tools/sysv/stage5-guest-qt2.sh`, `tools/sysv/stage5-guest-qt3.sh`.
- **Evidence:** `docs/evidence/sysv-kde-eval/unixware10-qt2-attempt.txt`,
  `docs/evidence/sysv-kde-eval/unixware10-qt3-attempt.txt`. Media/SHA-256 values are recorded in
  `docs/KDE_CEILING.md`; nothing is committed from the downloaded archives.
- **Other AT&T-lineage systems (scope note):** UnixWare 7 (SVR5) Skunkware only packages KDE
  1.1.2; SCO OpenServer 6 (SVR5) shipped KDE 3.5; SCO OpenServer 5.0.7 (SVR3.2/Xenix) Update Pack 3
  release notes contain no KDE. See `docs/KDE_CEILING.md` for lineage, media availability and
  licence status.

---

## Stage 7 — Scripted end-to-end verification (2026-12-25)

**Outcome:** the two desktop tracks and the original AT&T System V toolchain are
now verified by scripted, repeatable end-to-end suites on fresh working copies
of the out-of-tree UnixWare 1.0 (SVR4.2) images. Every suite boots QEMU
headless, drives the guest over the telnet console and QEMU monitor, captures
real screendumps and asserts concrete evidence (running processes, files
changed on disk through the real tools, non-blank/non-login pixels). Raw
transcripts and session screenshots are committed under
`docs/evidence/sysv-e2e/`.

| Suite | Result | Evidence | Asserted |
| --- | --- | --- | --- |
| `sysv-e2e-kde` — `tests/sysv/run-e2e-kde.sh` | **PASS** (20/20 checks) | `docs/evidence/sysv-e2e/kde112-e2e.txt`, `docs/evidence/sysv-e2e/kde112-e2e-session.png` | fresh copy of the Stage 4 KDE 1.1.2 image (`unixware10/unixware10x86-lemu/unixware10.qcow2`) on mon 4485 / telnet 25523; C11 `reunix-ed`/`reunix-fm` built in-guest with gcc 2.95.3 from `tools/sysv/hybrid/`; X :0 + `kwm`, `kpanel`, `kfm`, `krootwm` running; `reunix-ed` launched and `/usr/bin/ed` rewrote `/work/reunix/e2e.txt` (marker present, original line retained); `reunix-fm` running and its real `/usr/bin/ls -la /work/reunix` window mapped; screendumps 1280x1024 non-blank (final session non-black ~0.75, >25 colours) and 44% of pixels changed vs. the pre-session login screen |
| `sysv-e2e-xfce` — `tests/sysv/run-e2e-xfce.sh` | **PASS** (16/16 checks) | `docs/evidence/sysv-e2e/xfce38-e2e.txt`, `docs/evidence/sysv-e2e/xfce38-e2e-session.png` | fresh copy of the Stage 6 Xfce image (`cde/uxdir/unixware10.qcow2`) on mon 4495 / telnet 25533; `xfwm -version` = Xfwm 3.8.18, glib/gtk 1.2.10; X :0 + `xfwm`, `xfce` panel, `xftree`, `xterm` running; `xsetroot` rc 0; xterm launched `/bin/sh` in the guest and wrote `UNIX_SV ... 4.2`; screendumps 1280x1024 non-blank (non-black ~0.98, 33 colours) and 24% of pixels changed vs. the login screen |
| `sysv-e2e-att-tools` — `tests/sysv/run-e2e-att-tools.sh` | **PASS** (12/12 checks) | `docs/evidence/sysv-e2e/att-tools-e2e.txt` | original AT&T tools work inside the guest on real files: `ed` (append + retained line), `ex`/`vi` (substitution on disk, plus interactive `/usr/bin/vi` on the telnet pty), `sed`, `awk`, `sh`, tar archive/list, cpio archive/list, `compress`/`uncompress` round trip |
| `sysv-scripts-parse` — `tests/sysv/run-sysv-script-check.sh` | **PASS** (39 scripts at merge) | manifest log | `bash -n` on every `tools/sysv/**/*.sh` and `tests/sysv/*.sh` |

Notes and root causes found while running the suites for real:

- **Two different KDE images existed.** The Stage 4 image
  (`unixware10/unixware10x86-lemu/unixware10.qcow2`) has the complete KDE 1.1.2
  application set (`kfm`, `kvt`, `kedit`, `kcalc`) but no `/work/reunix`; the
  Stage 3-derived hybrid image (`hybrid/unixware10.qcow2`) has the C11 hybrid
  wrappers but no `kfm`. The e2e suite therefore uses the Stage 4 image and
  builds `reunix-ed` / `reunix-fm` in-guest from the repository's C11 sources
  via TFTP + `/opt/gcc295/bin/gcc` (~20 s), giving one image that proves both
  the full desktop and the HYBRID applications.
- **Stock xdm/X session race.** UnixWare 1.0 boots into the stock UnixWare X
  login (`xdm` on `:0`), and the telnet login's `Display Desktop (y/n)?`
  prompt can also start a desktop tied to that pty. The suites are idempotent
  on a fresh copy: they answer `n`, kill `xdm` and any `/usr/X/bin/X` (twice,
  in case init respawns `xdm`), then start their own X `:0` and WM/panel
  directly. They also set `trap '' HUP` and hold the telnet connection open
  until the final screendump because UnixWare SIGHUPs foreground children when
  the telnet session closes.
- **Media remains out-of-tree.** The suites never modify the source images
  (fresh copies in `~/.capy/work/sysv/e2e/`) and exit 2 (`BLOCKED`) when the
  UnixWare image or LEMU QEMU binary is missing, which is the expected state on
  machines without the media.

---

## Stage 8 — boot straight into the {KDE 1.1.2, Xfce 3.8} desktops (2026-12-25)

**Outcome:** PASS. Both UnixWare 1.0 (AT&T SVR4.2) VMs now start their desktop at boot instead of the stock Univel `xdm` login dialog. No kernel, ABI, or base OS change; the historical UnixWare userland stays intact.

- **Root cause:** `/etc/rc2.d/S69xdm` starts `/usr/X/bin/xdm`, which owns X `:0` and shows the Univel login dialog. `/etc/rc2.d/S69xdm` is now moved to `/etc/rc2.d/xdm.disabled`.
- **Boot-time autostart:** `stage8-guest-autostart.sh` installs the desktop session as `/usr/local/sbin/reunix-desktop` and adds `/etc/rc2.d/S99reunix-desktop` (run by `/sbin/rc2` with `start` at boot). The session backgrounds X `:0` and the desktop apps with stdin `/dev/null` and logs under `/work/*-s8.log`; the processes are orphaned onto init and survive the rc script exit.
  - KDE image: `tools/sysv/stage8-kde-session.sh` launches X :0 + `kfm`, `krootwm`, `kpanel`, `kwm`, `kvt` (HYBRID AT&T Bourne shell), `kedit`, `kcalc`, and a `kfm` desktop window. The ReUnix HYBRID apps built from `tools/sysv/hybrid/` (`reunix-ed`, `reunix-fm`, `reunix-apps`, `kvt`) are also installed and wired into the desktop with ORIGINAL / MODERN / HYBRID labels.
  - Xfce image: `tools/sysv/stage8-xfce-session.sh` launches X :0 + `xfwm`, `xfce` panel, `xftree`, `xterm`. `LD_LIBRARY_PATH=/usr/X/lib:/usr/local/lib:/usr/lib` is set explicitly because rc2 does not source a login environment (`libXext.so.1` is required by the GTK 1.2 panel).
- **Verification (headless QEMU monitor `screendump` + guest `ps -ef` after a fresh boot):**
  - KDE: `xdm` absent, `/usr/X/bin/X :0 -xnetaccess on`, `kwm`, `kpanel`, `kfm`, `krootwm`, `kvt`, `kedit`, `kcalc` running; desktop visible with all MODERN/HYBRID/ORIGINAL entries. Re-launching the HYBRID apps from the desktop produced windows titled `[HYBRID] ReUnix Editor - Xlib C front-end + AT&T System V /usr/bin/ed` and `[HYBRID] ReUnix Files - Xlib C front-end + AT&T System V ls/cp/mv/tar/compress`.
  - Xfce: `xdm` absent, `/usr/X/bin/X :0 -xnetaccess on`, `xfwm`, `xfce`, `xftree`, `xterm` running; Xfce 3.8 panel that was missing without `LD_LIBRARY_PATH` now appears.
- **Evidence:** [KDE 1.1.2 boot desktop](evidence/sysv-kde-eval/unixware10-kde112-stage8-autostart.png), [HYBRID windows on KDE desktop](evidence/sysv-kde-eval/unixware10-kde112-stage8-hybrid-windows.png), [Xfce 3.8 boot desktop](evidence/sysv-cde-eval/unixware10-xfce38-stage8-autostart.png).
- **Scripts:** `tools/sysv/stage8-autostart.sh` (host: install, reboot, verify, screendump), `tools/sysv/stage8-guest-autostart.sh` (guest installer), `tools/sysv/stage8-kde-session.sh`, `tools/sysv/stage8-xfce-session.sh`. Hybrid binaries are rebuilt in the guest by `tools/sysv/hybrid-guest-build.sh` from the C11 sources under `tools/sysv/hybrid/`.
- **One-command launch:**
  ```sh
  # KDE 1.1.2 desktop
  UNIXWARE_RAM=96 UNIXWARE_MON_PORT=4445 UNIXWARE_TELNET_PORT=25023 \
    tools/sysv/run-unixware10.sh -display cocoa,zoom-to-fit=on

  # Xfce 3.8.18 desktop
  REUNIX_UNIXWARE_DIR=$HOME/.capy/work/sysv/cde/uxdir UNIXWARE_RAM=128 \
    UNIXWARE_MON_PORT=4465 UNIXWARE_TELNET_PORT=25333 \
    tools/sysv/run-unixware10.sh -display cocoa,zoom-to-fit=on
  ```

---

## Stage 9 — ReUnix Desktop 1.0: modern C11/Xlib desktop on AT&T SVR4.2 (2026-12-25)

**Outcome:** PASS. The Xfce 3.8 image now boots into **ReUnix Desktop 1.0**, a native C11/Xlib desktop
with FreeType anti-aliased Type 1 text, SDF vector icons, gradients, rounded SHAPE windows, a
reparenting window manager, Files/Editor/System Info apps and original AT&T `vi`/`ed` launchers.
Xfce 3.8 / GTK 1.2 is no longer started.

### Why not Xfce 4.20 / GTK 3.24 (hard evidence)

- Live probe (`docs/evidence/sysv-modern/xprobe.txt`): X server is `USL's XWIN WGS with VGA256
  display. [(using vt01)] release=4 protocol=11.0`; 1280x1024, depth 8, one PseudoColor visual;
  extensions are **only SHAPE and XIdle**. RENDER, XFIXES, Composite, RANDR, MIT-SHM, XTEST and
  BIG-REQUESTS are **absent**. No XRender => no Xft/Pango/Cairo AA stack; no X11R6 server exists for
  SVR4.2.
- Toolchain: gcc 2.95.3 (C89, no C99), no pthreads, no iconv, 64 MiB kernel memory ceiling; the
  earlier attempts already established GLib 2/GTK 2/GTK 3/Xfce 4 fail here.
- Therefore the 2026-modern desktop is delivered as new C code that runs on the real X11R5 8-bit
  server: `tools/sysv/modern-desktop/` (`rd_gfx.c` 8-bit RGB→palette canvas + SDF shapes + FreeType
  glyph cache; `rd_apps.c` Files/Editor/System Info; `rd_desktop.c` WM/panel/dock/menu/wallpaper).
  FreeType 2.1.10 is compiled in-guest from upstream sources (minimal Type 1 modules) and renders the
  original USL Type 1 fonts anti-aliased.

### Build & boot

```sh
# Host: fetch FreeType 2.1.10 + stage sources into the TFTP root
REUNIX_SYSV_WORKDIR=$HOME/.capy/work/sysv \
UNIXWARE_TFTP_DIR=$HOME/.capy/work/sysv/modern/tftproot \
  tools/sysv/stage9-fetch.sh

# Boot the UnixWare 1.0 image (private copy, LEMU QEMU with wd8003 + TFTP)
REUNIX_UNIXWARE_DIR=$HOME/.capy/work/sysv/modern/uxdir \
UNIXWARE_RAM=128 UNIXWARE_MON_PORT=4525 UNIXWARE_TELNET_PORT=25623 \
UNIXWARE_TFTP_DIR=$HOME/.capy/work/sysv/modern/tftproot \
  tools/sysv/run-unixware10.sh

# In the guest (root over telnet): fetch + build FreeType + desktop + install autostart
sh /tmp/stage9-guest-build.sh
```

Boot verification (fresh reset of the image, headless): `xdm` absent; `/usr/X/bin/X :0 -xnetaccess
on`; `/usr/local/bin/reunix-desktop` running; Files opens `/work/reunix` (`notes.txt`,
`welcome.txt`) and System Info is shown; 1280x1024 screendump is non-blank and shows the desktop.
Interaction verified through QEMU monitor input: Applications menu → Text Editor, typed
`hello`/`reunix`, Ctrl+S saved 381 bytes to `/work/reunix/notes.txt`.

Evidence: `docs/evidence/sysv-modern/limits-and-session.txt`, `xprobe.txt`,
`reunix-desktop-1.0-boot.png`; showcase screenshot `docs/screenshots/sysv-reunix-desktop-1.0.png`.
Final image copy: `~/.capy/artifacts/captain-unix-captain/handoffs/REUN-38/reunix-sysv-desktop-1.0.img`
(qcow2, 472,711,168 bytes; load with the LEMU QEMU command above).

**Release:** stable release
[`v0.1.2-sysv-desktop`](https://github.com/haseeb-heaven/ReUnix/releases/tag/v0.1.2-sysv-desktop)
carries `reunix-sysv-desktop-1.0.img`, `reunix-sysv-desktop-1.0.iso` and
`SHA256SUMS`; it supersedes the deleted `v0.1.0-xfce38` prerelease.

---

## Stage 9b — ReUnix Desktop 1.0 Preview: full C11 app suite (2026-12-26)

**Outcome:** PASS. The Stage 9 desktop now ships as **ReUnix Desktop 1.0 Preview** for the
**ReUnix Modern** line (AT&T System V Release 4.2 / UnixWare 1.0), still a pure C11/Xlib
binary built in-guest with gcc 2.95.3 and rendered on the real X11R5 8-bit XWIN server.

### Apps (all in `tools/sysv/modern-desktop/`, no C++/scripts in the OS code)

- **Pointer cursor** — `XC_left_ptr` via `XCreateFontCursor` on every window, with a bitmap
  fallback; visible in every capture.
- **Calculator** — native keypad with + - * / % = C CE handling.
- **Clock & Calendar** — analog clock with second hand, digital time and a month calendar.
- **Terminal** — `/dev/ptmx` pty, `/bin/sh` (AT&T Bourne shell) child, typed input and output.
- **System Monitor** — SVR4 `sysinfo` CPU states and kernel counters, `ps -ef` process list and
  Kill PID.
- **Image Viewer** — PPM P6/P3 viewer with scaling, reading the root screenshots.
- **Archive Manager** — tar / cpio / compress listing of `/work/reunix/demo.tar`.
- **Disk Usage** — `df -k` and `du -sk` analyzer.
- **Settings** — wallpaper and accent selection persisted to `/work/reunix/desktop.conf`.
- **Package Manager** — offline repo `/work/reunix/repo` (`hello` 1.0 / 2.0 with MANIFEST
  FNV-1a hashes): Install (verified `hello 2.0`), Verify (`verified hello 2.0: 1 files OK`),
  Rollback (`rolled back hello to 1.0`) and Remove, state under `/work/reunix/pkg`.
- **Menu Editor** — show/hide each Applications entry, live update, saved to
  `/work/reunix/menu.conf`.
- **Take Screenshot** — root capture to `/work/reunix/screenshots/shot-*.ppm` (verified file).
- **Files / Editor / System Info** — retained from Stage 9, plus Files copy / paste / rename /
  delete / permissions actions and Editor Ctrl+O/W/F prompts.

### Shell features

- **Workspaces** — 4 workspaces, panel switcher buttons and Ctrl+Alt+Left/Right shortcuts;
  switching unmaps the other workspace's windows and shows a notification toast.
- **Alt+Tab** — cycling through the current workspace's windows (global `XGrabKey`).
- **Notifications** — `rd_notify` toast window (top-right, 3.6 s).
- **Applications menu** — 17 entries with ORIGINAL/MODERN/LEGACY badges.

### Fixes from live guest testing

- Menu and notification windows are mapped before `rd_present` so the 8-bit X server keeps the
  drawn pixels on the first frame.
- Workspace buttons use a fixed right-anchored geometry so the hit test matches the drawn
  buttons.
- Package version detection skips non-version entries (e.g. `VERSIONS`) and tolerates the
  in-guest `snprintf` that ignores the `%-` flag.
- Clock repaints every 5 s instead of every second, keeping interaction responsive on the
  emulated CPU.

### Evidence

`docs/evidence/sysv-modern/desktop-preview-hero.png`, `apps-menu.png`, `calculator.png`,
`clock-calendar.png`, `terminal.png`, `settings.png`, `menu-editor.png`, `package-verify.png`,
`workspace-2.png`, `image-viewer.png`, `archive-manager.png`, `disk-usage.png`; showcase
screenshot `docs/screenshots/sysv-reunix-desktop-1.0.png`.

---

## Stage 7 — retry KDE 2/3 on the SVMMLIM-fixed guest (2026-12-25)

- Status: Qt 2.3.1 **PASS** (build + link + moc/uic); KDE 2.2.2 kdelibs **PARTIAL/BLOCKED**
  at kdecore `kextsock.cpp`; Qt 3.3.8 **PASS configure/qmake + compile, FAIL link**
  (`ld: failed to set dynamic section sizes: Memory exhausted`); KDE 3.5 not attempted.
- Guest: private copies of the Stage 4 image under `~/.capy/work/sysv/stage7/` and
  `stage7q3/`, booted with 128 MiB RAM (`UNIXWARE_RAM=128`). Kernel limits verified:
  `idtune -g SVMMLIM` → `0x7FFFFFFF`, `MAXUMEM` 32768, `MAXPMEM` 16384, `ARG_MAX` 51200.
  Usable user memory still caps at ~25 MB per process (malloc probe).
- Qt 2.3.1: same configure and codec stubs as Stage 5; `qjpunicode.cpp` restored and
  compiled; lib linked from a GNU `ar` archive → `libqt.so.2.3.1` (8,700,426 B);
  `moc` 534,386 B; `uic` 329,855 B built at `-O0`.
- kdelibs 2.2.2: configured with `--disable-threading --without-ssl`, `arts` removed from
  `subdirs` (aRTS/pthreads not built), zlib built from Qt's bundled zlib, compat shims for
  gethostname/usleep/strtoll/X_GETTIMEOFDAY/XInternAtoms + SM/ICE stubs, X11R6 keysym
  defines, `sa_family_t`. dcop and libltdl built; kdecore stops at `kextsock.cpp` (g++
  exits 1 after warnings, no object; memory ceiling).
- Qt 3.3.8: `qmake` now builds (SVMMLIM fix), configure completes, all library objects
  compile at `-O0`; final `libqt.so.3.3.8` link fails with GNU ld memory exhaustion in
  the ~25 MB user-memory guest. Configure's project discovery also needed a `split`
  utility (C, added in the guest) and direct `qmake` invocation for `src/qt.pro`/`moc.pro`.
- Hybrid apps: KDE 2 `.desktop` wrappers prepared under `tools/sysv/hybrid/desktop-kde2/`
  (not deployed; no KDE 2 session reached).
- Evidence: `docs/evidence/sysv-kde-eval/unixware10-stage7-{qt2,kdelibs2,qt3}.txt`;
  ceiling table updated in `docs/KDE_CEILING.md`.

