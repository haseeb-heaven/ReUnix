# ReUnix — Unix remastered for modern Desktop OS

<p align="center">
  <img src="assets/reunix-logo.svg" alt="ReUnix — Unix remastered for modern Desktop OS" width="760">
</p>

<p align="center">
  <strong>A complete, end-to-end modern Unix operating-system project in pure C.</strong><br>
  Preserving the original Unix source code from original authors while delivering a practical x86 (32-bit) desktop system.<br>
  Unix lineage is exclusively AT&amp;T Bell Labs Research Unix (V7 foundation, selected V10 userland) and Unix System III/IV/V material with recorded provenance; no other Unix-like OS code is included.
</p>

<p align="center">
  <a href="https://github.com/haseeb-heaven/ReUnix/actions">
    <img src="https://shieldcn.dev/github/ci/haseeb-heaven/ReUnix.svg?workflow=ci.yml&branch=develop&variant=secondary" alt="CI status">
  </a>
  <a href="https://github.com/haseeb-heaven/ReUnix/stargazers">
    <img src="https://shieldcn.dev/github/stars/haseeb-heaven/ReUnix.svg?variant=secondary" alt="GitHub stars">
  </a>
  <a href="https://github.com/haseeb-heaven/ReUnix/blob/develop/LICENSE">
    <img src="https://shieldcn.dev/github/license/haseeb-heaven/ReUnix.svg?variant=secondary" alt="MIT license">
  </a>
  <img src="https://shieldcn.dev/badge/language-C11-00599C.svg?variant=secondary" alt="C11">
  <img src="https://shieldcn.dev/badge/target-x86--32-orange.svg?variant=secondary" alt="x86 (32-bit) target">
</p>



ReUnix is a reimplementation: a full, end-to-end effort to preserve the spirit and behavior of Research Unix Version 7 while building a modern desktop OS around that foundation. The historical foundation is Research Unix V7 by Dennis M. Ritchie and Ken Thompson, and ReUnix supports historical code from **Research Unix**, **AT&T Unix System III**, and **AT&T Unix System IV** (including networking) — sourced strictly from original **AT&T / Bell Labs** Unix only, never from outside Bell Labs. </br>
UDE (_Unix Desktop Environment_), its drivers, modernization work, and all new components are developed separately and are not attributed to them.

## Mission

ReUnix is a full modern desktop operating-system reimplementation of the original AT&T / Bell Labs Research Unix lineage. Its goal is a usable, bootable, maintainable modern Unix desktop operating system with:

- A genuine Research Unix V7-descendant kernel and userland, with support for historical **AT&T Unix System III** and **AT&T Unix System IV** code (including networking), strictly from original AT&T / Bell Labs Unix sources only.
- x86 (32 Bit) boot and hardware support for QEMU and documented real-machine targets.
- A graphical desktop, compositor, window manager, terminal, file manager, launcher, and settings tools.
- The original shell, utilities, process model, filesystem semantics, and command-line workflow.
- A disciplined C11 codebase with reproducible builds and historical change tracking.
- A long-term 64-bit evolution plan after the 32-bit foundation reaches stable release quality.

The current implementation and boot materials are strictly for 32-bit x86. Do not add ARM, x86-64, or other architecture support to the current bring-up track.

The project is being built in vertical slices: every layer must be bootable, testable, and useful before the next layer expands.

## Project direction

- Preserve the V7 process, filesystem, TTY, shell, utilities, and programming model.
- Restrict all historical Unix code (including Research Unix, Unix System III, Unix System IV, and networking) strictly to original AT&T / Bell Labs Unix sources, never from outside Bell Labs.
- Use Robert Nordier's V7/x86 as the planned x86 (32 Bit) source foundation after its source and licensing are reviewed.
- Add graphical facilities above the existing userland rather than replacing `sh`, `ls`, `cp`, `mv`, `rm`, `vi`, or `ed`.
- Keep historical source snapshots and change records reviewable.
- Use C11 for new and modernized C code; use x86 (32 Bit) assembly only where the target requires it.

## Repository structure

```text
ReUnix/
├── kernel/       x86 (32 Bit) kernel, drivers, interrupts, memory, filesystem
├── gui/          UDE (Unix Desktop Environment), compositor, windows, terminal, file manager
├── user/         Modernized and new user-space programs
├── vendor/       Local upstream sources and reviewed third-party dependencies
├── include/      Public C interfaces and version definitions
├── src/          Host-side tools and bootstrap utilities
├── tests/        Build, behavior, and regression tests
├── docs/         Architecture, acquisition, bring-up, and historical records
└── assets/       Project branding and documentation graphics
```

## Build the current C foundation

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/reunix-info
```

Expected banner:

```text
ReUnix V7 foundation — historical Thompson-Ritchie Kernel attribution
Research Unix V7 reimplementation foundation
Architecture: x86 (32 Bit)
```

## Screenshots

Verified end-to-end in QEMU (`qemu-system-i386 -M pc -m 32M -vga std`) running the C11-modernized Research Unix V7/x86 kernel and fullscreen `1280x720x32` UDE desktop (auto-launched on boot):

### Root & User Account Setup / Sign-In

![ReUnix V7/x86 Account Login](assets/screenshots/desktop-login.png)

### Fullscreen ReUnix UDE Desktop, Start Menu, Terminal, and File Manager

![ReUnix V7/x86 UDE Desktop](assets/screenshots/desktop-boot.png)

### Unix Editor & Live Research Unix V7 Userland

![ReUnix V7/x86 Unix Editor](assets/screenshots/desktop-notepad.png)

Build and boot the disk image (press `Enter` at `BOOT [hd(0,0)unix]:`; omit `-full-screen` for a scaled window):

```sh
cmake -S . -B build
cmake --build build --parallel
make run-x86
# Or run QEMU directly:
qemu-system-i386 -M pc -m 32M -drive file=build-x86/reunix-0.0.2-x86.img,format=raw,media=disk -vga std -display cocoa,zoom-to-fit=on -full-screen -serial stdio
```

## End-to-end roadmap

1. Import and document the pristine V7/x86 baseline.
2. Build and boot the unmodified baseline under QEMU.
3. Establish the x86 (32 Bit) framebuffer, keyboard, mouse, storage, and diagnostics interfaces.
4. Modernize the build boundary to C11 without changing Unix semantics.
5. Add UDE windowing, terminal, file manager, launcher, and desktop components.
6. Add packaging, installation, recovery, release testing, and long-term maintenance workflows.
7. Validate historical behavior and document every justified deviation.

See [docs/ACQUISITION_PLAN.md](docs/ACQUISITION_PLAN.md) for the complete source acquisition and bring-up plan.
See [docs/BOOTABLE_IMAGE.md](docs/BOOTABLE_IMAGE.md) for the current ISO, disk-image, and QEMU validation workflow.

## Attribution

ReUnix pays tribute to Dennis M. Ritchie and Ken Thompson, whose work on Unix established the historical foundation this project studies. See [THIRD_PARTY.md](THIRD_PARTY.md) and [HISTORICAL_CHANGES.md](HISTORICAL_CHANGES.md) for the attribution and preservation policy.

## License

New ReUnix code is released under the MIT License. Historical Unix source and third-party components retain their own notices and licenses; they are not relicensed by this repository.
