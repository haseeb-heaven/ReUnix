# ReUnix — Preserving and modernizing the Bell Labs / AT&T Unix legacy

<p align="center">
  <img src="assets/reunix-logo.svg" alt="ReUnix — Unix remastered for modern Desktop OS" width="760">
</p>

<p align="center">
  <strong>A long-term Unix preservation and modernization project in C.</strong><br>
  Preserving original Bell Labs Research Unix and AT&amp;T System V heritage while developing a modern x86 desktop environment.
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
</p>

ReUnix is a pure-C **strictly AT&T / Bell Labs Unix** operating-system preservation and modernization project (**not Linux, not BSD, not illumos**). It spans the original **Bell Labs Research Unix lineage (V1–V10)** and **AT&T UNIX System III / System V (SVR4)**, paired with one unified, **MATE-inspired hybrid graphical desktop** built over AT&T Unix userland (`17` native GUI applications + `42` AT&T Unix CLI tools in one coherent launcher, with no separate modes).

The project has **two distinct historical preservation tracks**. They share the ReUnix project identity and desktop ambitions, but they are not one blended kernel or a claim that Research Unix V7 and System V are the same codebase.

## Mission

ReUnix has two complementary goals:

1. Preserve and modernize the Research Unix lineage, starting with Version 7 (V7), while developing the ReUnix Unix Desktop Environment (UDE).
2. Establish a future x86-64 preservation and modernization track based on original AT&amp;T UNIX System V source, with SVR4 as the principal target for a complete workstation-class system.

The long-term vision is a usable Unix desktop that respects the original systems: retain historical code and behavior where possible, make architecture-specific changes explicit, and keep new desktop and compatibility work clearly separated from historical source.

## Preservation tracks

### Track A — Research Unix (V1–V10) & System III / System V Bring-Up

The active IA-32 foundation preserves the Bell Labs Research Unix lineage (Research Unix V7 kernel/userland plus Research Unix V10 utilities) associated with Dennis M. Ritchie and Ken Thompson, alongside AT&T System III / System V compatibility:

- Preserve original Bell Labs Research Unix (V1–V10) and AT&T System III / System V kernel, shell, utilities, and interfaces.
- Continue the 32-bit IA-32 bring-up and validation work strictly on AT&T / Bell Labs Unix (never Linux).
- Run one unified MATE-inspired Hybrid Desktop over Microwindows/Nano-X with native C11 GUI apps (`UFiles`, `UEditor`, `UTerminal`, `UMonitor`, `UTaskManager`, `UDiskUsage`, `UDocumentViewer`, `UViewer`, `UPaint`, `UArchive`, `UCalculator`, `UCalendar`, `UClock`, `UScreenshot`, `USettings`, `USysInfo`, `UAbout`) alongside `42` AT&T Unix CLI utilities (`sh`, `ed`, `ls`, `grep`, `ps`, `tar`, `df`, `du`, `mk`, `hoc`, etc.).

The current V7 bring-up remains a 32-bit x86 target. This is the active foundation track; it is not being silently converted into SVR4.

### Track B — AT&T System V and SVR4 (future x86-64 preservation track)

Upstream AT&T / Bell Labs Unix source references (full index in [docs/UNIX_SOURCES.md](docs/UNIX_SOURCES.md)):
- Research Unix V7 / V8 / V10: `https://github.com/DoctorWkt/v7`, `https://github.com/Alhadis/Research-Unix-v8`, `https://github.com/Alhadis/Research-Unix-v10`
- AT&T Unix History & SVR2: `https://github.com/dspinellis/unix-history-repo`, `https://github.com/calmsacibis995/svr2-src`, `https://github.com/ryanwoodsmall/oldsysv`
- AT&T UNIX System V Release 4 / 4.2: `https://github.com/calmsacibis995/svr4-src`, `https://github.com/calmsacibis995/svr4-v4`, `https://github.com/calmsacibis995/svr4-src-3b2`, `https://github.com/calmsacibis995/usl-svr42`

The future System V track will study and preserve original AT&amp;T UNIX System V source, with UNIX System V Release 4.2 (SVR4.2) as the leading candidate for a full x86-64 workstation port.

Its goals are to:

- Preserve original System V kernel and userland code wherever technically and legally possible.
- Develop a native x86-64 architecture port, rather than presenting a 32-bit guest running on a 64-bit processor as a 64-bit port.
- Retain and bring up the original System V facilities, including its process, memory, filesystem, IPC, terminal, and networking subsystems.
- Evaluate the existing System V TCP/IP, STREAMS, sockets, NFS, libraries, and development tools for the target configuration.
- Bring up an X Window System environment and build or adapt a ReUnix desktop environment above it.
- Consider a 32-bit compatibility execution environment to preserve original applications where practical.
- Document every architecture change, compatibility layer, source import, and deviation from historical behavior.

This is a planned research and engineering track, not a claim that SVR4.2 already builds or boots on x86-64 in this repository. The exact source baseline, source provenance, licensing, ABI strategy, and porting scope must be audited before implementation begins.

## Desktop vision

ReUnix aims to provide a coherent graphical Unix workstation while keeping the operating-system lineage underneath it understandable and attributable.

The desktop direction includes:

- A ReUnix desktop environment with a window manager, panel, launcher, terminal, file manager, settings, and session management.
- Support for an appropriate graphics stack for each preservation track.
- Preservation of the original command-line environment alongside graphical applications.
- Clear separation between historical window-system components, third-party software, and ReUnix-developed desktop components.

The desktop must not be confused with the historical operating systems themselves. ReUnix UDE is new project work, not an original Bell Labs or AT&amp;T component.

## Engineering and preservation principles

- **Preserve before replacing:** retain original source and behavior when possible.
- **Separate the lineages:** V7 and System V remain distinct source and architecture tracks.
- **Make ports explicit:** architecture-specific code belongs in clearly identified architecture directories and interfaces.
- **Keep provenance:** record upstream repositories, exact revisions, file-level notices, modifications, and generated artifacts.
- **Respect licensing:** historical Unix source and third-party components retain their own terms. The repository's MIT license applies only to new ReUnix code where explicitly stated; it does not relicense imported historical material.
- **Test complete systems:** boot, shell, storage, process management, networking, graphical sessions, and sustained desktop use must be validated independently.
- **Use modern tooling carefully:** C11 and contemporary build/test tools may be used for new and modernized code without misrepresenting historical code as original.

## Repository structure

The current repository contains the early V7 foundation and project documentation. Future System V work should be isolated rather than mixed into the V7 kernel tree. The eventual organization is expected to distinguish the tracks, for example:

```text
ReUnix/
├── tracks/
│   ├── research-unix-v7/       V7 source, x86 bring-up, preservation patches
│   └── system-v-svr4/          System V source audit and future x86-64 port
├── gui/
│   └── ude/                    ReUnix-developed desktop environment
├── user/                       New tools and clearly identified clean-room work
├── vendor/                     Reviewed third-party dependencies
├── docs/
│   ├── v7/                     V7 provenance, architecture, and bring-up
│   ├── system-v/               System V provenance, ABI, and porting plans
│   └── desktop/                 UDE and graphics architecture
├── tests/
├── assets/
└── ...
```

This is a target organizational model, not a statement that these directories or both port implementations already exist.

## Current V7 development

The active implementation and boot materials remain focused on the existing 32-bit x86 V7 foundation. Do not introduce unreviewed x86-64 or System V code into that bring-up path.

Build the current C foundation:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/reunix-info
```

Build and boot the ReUnix `0.0.4` UDE desktop disk image or ISO in QEMU (press `Ctrl-D` at the single-user `#` prompt if prompted):

```sh
cmake -S . -B build
cmake --build build --parallel
make run-x86
# Build bootable El Torito ISO:
make x86-iso
# Or run QEMU directly:
qemu-system-i386 -M pc -m 128M -rtc base=utc -drive file=build-x86/reunix-0.0.4-x86.img,format=raw,media=disk -vga std -display cocoa,zoom-to-fit=on -serial stdio
```

## Screenshots

Verified `1280x720x32` QEMU captures of ReUnix `0.0.4` running the unprivileged (`reunix`, `uid=1000`) unified hybrid Microwindows / Nano-X UDE desktop, MATE-inspired launcher (`14` native C11 GUI apps + `42` V7/V10 Unix CLI utilities across `6` categories), 2-pane `UFiles`, scientific `UCalculator`, 7-tab `UMonitor`, and 12-theme `USettings` (`23/23` CTest passing, `PASS qemu-mouse-cursor`, `PASS kernel-security-guard`):

### UDE Desktop (`Breeze Dark`, `uid=1000`)

![ReUnix UDE Desktop](docs/screenshots/ude-mw-desktop.png)

### Unified MATE-Style Launcher (GUI Apps & Unix CLI Tools)

![ReUnix Unified Launcher](docs/screenshots/ude-mw-launcher-search.png)

### 2-Pane UFiles & Scientific UCalculator

![ReUnix UFiles](docs/screenshots/ude-mw-files.png)
![ReUnix UCalculator](docs/screenshots/ude-mw-calc.png)

### 7-Tab UMonitor (Real Kernel Telemetry) & 12-Theme USettings

![ReUnix UMonitor Overview](docs/screenshots/ude-mw-sysmon-overview.png)
![ReUnix USettings 12 Themes](docs/screenshots/ude-mw-settings-themes.png)

See [docs/ACQUISITION_PLAN.md](docs/ACQUISITION_PLAN.md) for the current source acquisition and bring-up plan.
See [docs/BOOTABLE_IMAGE.md](docs/BOOTABLE_IMAGE.md) for the current image and QEMU validation workflow.
See [THIRD_PARTY.md](THIRD_PARTY.md) and [HISTORICAL_CHANGES.md](HISTORICAL_CHANGES.md) for source attribution and preservation policy.

## Historical attribution

ReUnix pays tribute to the original Unix work at Bell Labs, including the foundational contributions of Ken Thompson and Dennis M. Ritchie, and to the subsequent AT&amp;T System V development lineage. Attribution is attached to the source and work it actually describes; ReUnix UDE and other new components are not attributed to the historical authors.

## License

New ReUnix code is released under the MIT License where explicitly covered. Historical Unix source and third-party components retain their original notices and licenses; they are not relicensed by this repository. No historical source will be imported or redistributed until its provenance and applicable rights have been reviewed.
