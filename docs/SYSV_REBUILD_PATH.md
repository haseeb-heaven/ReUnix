# SVR4.2 rebuild path — from UnixWare 1.0 + KDE 1.1.2 to source-built SVR4.2

Current state: the System V KDE track boots a binary UnixWare 1.0 (SVR4.2-derived) image in
QEMU, with g++ 2.95.3, Qt 1.44 and KDE 1.1.2 built inside the guest (see
[SYSV_KDE_TRACK.md](SYSV_KDE_TRACK.md)). The kernel and libc come from the UnixWare binary.
The source integrated at `vendor/sysv/usl-svr42` is the SVR4.2 release tree. This document
defines how to replace the binary OS with a source-built one and the first measurable step.

## Requirements

| Item | Requirement | Current availability |
|---|---|---|
| Build host | UnixWare 1.0 guest in QEMU (SVR4.2-derived, native i386) or a 32-bit x86 SVR4.2 host. A Linux i386 host can be used only as a cross-build staging host; the produced OS remains AT&T SVR4.2. | QEMU 11.2.0 + UnixWare 1.0 image (stage 3) available on the device. |
| Toolchain | USL CCS (`cc -Xt -Kieee -Ki486`, `as`, `ld`, `m4`, `nm`, `mcs`, ...) or the SVR4.2 i386 cross-toolchain with the `i386` prefix that `uts.rulefile` names. `i386/uts` stays IA-32 only. | Guest has native USL `cc` 3.0 and GNU binutils/gcc 2.95.3. The `i386`-prefixed tools are absent (first failure recorded in `SYSV_SOURCE_MAP.md`). |
| Kernel config tools | `idbuild`, `idinstall` built from `i386/ktool/idtools`, plus `i386at/:mkhead` and `i386at/:mkmerge`. | Source present, not yet built. |
| Source layout | `/usr/src/common`, `/usr/src/i386`, `/usr/src/i386at` (the `Root` layout used by `:mkuts`), headers installed to `/usr/include` by `:mkhead`. | Submodule checkout available; must be staged in the guest. |
| Disk / RAM | 2–4 GB scratch disk for source + build tree + object files; 64 MB RAM and QEMU `pc` machine with IDE/VGA. | Guest root has ~140 MB free; attach a 2 GB second qcow2 (the Stage 3 setup already used one). |

## Path

1. **Stage the source inside the guest.** Copy the `usl-svr42` tree (or the `common`,
   `i386`, `i386at` subsets) to a 2 GB scratch disk, laid out under `/usr/src` so
   `${Root}/usr/src/${Work}/uts` resolves. Build the ktool:
   `cd ktool && i386make -f ktool.mk install` (or native `make` with the same variables).
2. **Provide the build toolchain.** Either use the USL CCS installed in the guest with
   `i386`-prefixed wrapper scripts (`i386cc -> cc -Xt -Kieee -Ki486`, and likewise `as`,
   `ld`, `m4`, `nm`, `make`, `ar`), or build the SGS tools from `i386/cmd/sgs`. Add
   `i386idinstall`/`idbuild` to `${CONF}/bin`. GCC 2.95.3 works for modules only with
   `-D__STDC__=0` (see `SYSV_SOURCE_MAP.md`); the USL `-Xt` compiler is the natural choice.
3. **Install the headers.** Run the `:mkhead` merge step into a staging root and set
   `INC=${ROOT}/i386/usr/include`. The kernel compile needs the header tree installed in the
   SVR4.2 layout, not only `-I` flags.
4. **Build the kernel.** From `i386at/uts`:
   ```sh
   UTSRULES=/usr/src/i386at/uts/uts.rulefile ROOT=/usr/src/root MACH=i386 TOOLS=/usr/ccs \
     i386make -P -f unix.mk util acc fs io mem proc net svc vpix unix
   ```
   This builds each subsystem's `Driver.o` and links the unix image with `svc/syms.o` and
   `svc/start.o`. Fix the first compile/link errors in source order, keeping every
   historical notice and recording behavior changes in `HISTORICAL_CHANGES.md`.
5. **Install and boot.** Copy the linked unix to `/stand/unix` (or the boot partition),
   update boot configuration, and boot in QEMU with `-m 64` (or 96). Compare `uname -a`
   (`UNIX_SV uxw 4.2 ...`) and dmesg output against the binary UnixWare 1.0 guest.
6. **Rebuild libc and userland.** Once the kernel boots, build `common/lib/libc`, i386 libc
   glue and the selected commands with the same toolchain, then rebuild Qt 1.44 / KDE 1.1.2
   against the source-built libc (keeping the Stage 3 `libcompat` shims until the rebuilt
   libc provides `snprintf`/`setenv`).

## First milestone (R1)

**R1 — "kernel modules compile and link from SVR4.2 source in the UnixWare guest."**

Acceptance evidence, reproducible inside the guest:

- the `unix.mk` `util acc fs io mem proc net svc vpix unix` targets complete with the
  `i386` wrapper toolchain;
- `pack.d/kernel/Driver.o` (or equivalent linked unix image) is produced, with SHA-256 and
  file size recorded;
- all source changes needed for the build are documented with historical notices intact.

R1 is the step that moves the track from "binary UnixWare + KDE 1.1.2" to "SVR4.2 compiled
from source". The following milestone R2 is the QEMU boot of that image to a shell.
