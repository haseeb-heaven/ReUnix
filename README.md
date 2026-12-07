# ReUnix — Unix remastered for modern Desktop OS

<p align="center">
  <img src="assets/reunix-logo.svg" alt="ReUnix — Unix remastered for modern Desktop OS" width="760">
</p>

<p align="center">
  <strong>A complete, end-to-end modern Unix operating-system project in pure C.</strong><br>
  Preserving the original Unix philosophy while delivering a practical IA-32 desktop system.
</p>

<p align="center">
  <a href="https://github.com/haseeb-heaven/ReUnix/actions/workflows/ci.yml"><img src="https://img.shields.io/github/actions/workflow/status/haseeb-heaven/ReUnix/ci.yml?branch=develop&style=for-the-badge&logo=github" alt="CI status"></a>
  <a href="https://github.com/haseeb-heaven/ReUnix/stargazers"><img src="https://img.shields.io/github/stars/haseeb-heaven/ReUnix?style=for-the-badge&logo=github&color=gold" alt="GitHub stars"></a>
  <a href="https://github.com/haseeb-heaven/ReUnix/blob/develop/LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue?style=for-the-badge" alt="MIT license"></a>
  <img src="https://img.shields.io/badge/language-C11-00599C?style=for-the-badge&logo=c&logoColor=white" alt="C11">
  <img src="https://img.shields.io/badge/target-IA--32-orange?style=for-the-badge" alt="IA-32 target">
</p>

ReUnix is a serious operating-system reimplementation: a full, end-to-end effort to preserve the spirit and behavior of Research Unix Version 7 while building a modern desktop OS around that foundation. The historical foundation is Unix V7 by Dennis M. Ritchie and Ken Thompson; UDE, its drivers, modernization work, and all new components are developed separately and are not attributed to them.

## Mission

ReUnix is a full modern desktop operating-system reimplementation of the original Research Unix lineage. Its goal is a usable, bootable, maintainable modern Unix desktop operating system with:

- A genuine V7-descendant kernel and userland.
- IA-32 boot and hardware support for QEMU and documented real-machine targets.
- A graphical desktop, compositor, window manager, terminal, file manager, launcher, and settings tools.
- The original shell, utilities, process model, filesystem semantics, and command-line workflow.
- A disciplined C11 codebase with reproducible builds and historical change tracking.
- A long-term 64-bit evolution plan after the 32-bit foundation reaches stable release quality.

The current implementation and boot materials are strictly for 32-bit x86. Do not add ARM, x86-64, or other architecture support to the current bring-up track.

The project is being built in vertical slices: every layer must be bootable, testable, and useful before the next layer expands.

## Project direction

- Preserve the V7 process, filesystem, TTY, shell, utilities, and programming model.
- Use Robert Nordier's V7/x86 as the planned IA-32 source foundation after its source and licensing are reviewed.
- Add graphical facilities above the existing userland rather than replacing `sh`, `ls`, `cp`, `mv`, `rm`, `vi`, or `ed`.
- Keep historical source snapshots and change records reviewable.
- Use C11 for new and modernized C code; use IA-32 assembly only where the target requires it.

## Repository structure

```text
ReUnix/
├── kernel/       Original V7 Unix Code: V7 kernel, system calls, drivers, configuration
├── userland/     Original V7 Unix Code: V7 headers, C library, support libraries, stubs
├── utils/        Original V7 Unix Code: V7 commands, tools, games
├── shell/        Original V7 Unix Code: V7 Bourne shell
├── gui/          UDE (Unix Desktop Environment), compositor, windows, terminal, file manager
├── include/      Public C interfaces and version definitions
├── src/          Host-side tools and bootstrap utilities
├── tests/        Build, behavior, and regression tests
├── vendor/       Upstream provenance, checksum manifests, reviewed third-party dependencies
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
ReUnix foundation — historical Thompson-Ritchie Kernel attribution
Desktop and system work derived from historical Unix V7
Version: 0.0.2-alpha
Architecture: IA-32
```

## End-to-end roadmap

1. Import and document the pristine V7/x86 baseline.
2. Build and boot the unmodified baseline under QEMU.
3. Establish the IA-32 framebuffer, keyboard, mouse, storage, and diagnostics interfaces.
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

