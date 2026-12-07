# ReUnix + UDE end-to-end implementation plan

> **Status:** execution plan for the 32-bit x86 implementation track. Progress through 2026-12-08: original V7 source imported into `kernel/`, `userland/`, `utils/`, and `shell/` with provenance checks; UDE core modules (framebuffer, font, compositor, WM, input, themes, host platform, file manager, terminal) implemented in C11 and covered by the CMake and plain-make test suites; end-to-end desktop session test and screenshot evidence added; `0.0.2-alpha` version metadata committed.

> **Product name:** ReUnix
>
> **Desktop name:** UDE — Unix Desktop Environment

## Goal

Build a bootable, maintainable, full modern desktop operating system on the original Research Unix V7 lineage, preserving the original kernel and userland while adding a practical graphical desktop for 32-bit x86.

UDE is an additional desktop layer. It does not replace the original V7 shell, commands, libraries, filesystem, process model, or system-call semantics.

## Non-negotiable constraints

- Current target: 32-bit x86 only, booted and tested with `qemu-system-i386`.
- New code: pure C11 plus target-required x86 assembly.
- Original Research Unix V7 source and userland remain preserved and identifiable.
- Robert Nordier’s V7/x86 port remains a separate upstream layer.
- New system calls are exceptional. Prefer existing V7 calls, devices, adapters, pipes, TTYs, and user processes.
- No C+, C++, Rust, Python, JavaScript, or modern desktop framework is required in the OS build.
- Historical source is never silently overwritten.
- Every changed historical file receives a provenance and behavior record.
- Final output must be a reproducible bootable ISO or disk image.

## Source and material map

| Layer | Local material | Role |
|---|---|---|
| Original V7 | `reunix-materials/upstream/original-v7-v7-src/` | Historical kernel, shell, commands, libraries, headers, docs, and `pcc` source |
| Original V7 lossless archive | `reunix-materials/upstream/original-v7-v7-src-c791eee.tar` | Preserves case-sensitive paths lost on case-insensitive hosts |
| V7/x86 port | `reunix-materials/extracted/v7x86-source/source-tree/` | Robert Nordier IA-32 boot, kernel, devices, userland port, and build procedure |
| V7/x86 archive | `reunix-materials/upstream/v7x86-0.8a-all.tar.xz` | Upstream distribution and notices |
| Reference VM | `reunix-materials/extracted/v7x86-vm/` | Disk image and emulator configurations |
| Bootable ISO | `reunix-materials/boot-images/reunix-v7x86-0.8a.iso` | Baseline QEMU/VM/optical-media boot artifact |
| GUI candidates | `reunix-materials/third_party/nuklear/`, `stb/`, `uthash/`, `microui/` | Optional C libraries after V7 compatibility review |
| Provenance docs | `COPYRIGHT`, `usr/release/LICENSE`, `docs/HISTORICAL_ATTRIBUTION.md` | Attribution and license preservation |

Tracked material records live in:

- `docs/MATERIALS_MANIFEST.md`
- `docs/SOURCE_INVENTORY.md`
- `docs/SOURCE_LAYERS.md`
- `docs/HISTORICAL_ATTRIBUTION.md`
- `docs/C11_MODERNIZATION.md`
- `docs/BASELINE_BUILD.md`
- `docs/TOOLCHAIN_MATRIX.md`

## Repository architecture

```text
vendor/original-v7/       pristine Research Unix V7 snapshot when imported
vendor/v7x86/             pristine Nordier V7/x86 snapshot when imported
vendor/patches/           reviewable downstream patches
kernel/original/          preserved build boundary or patch application layer
kernel/x86/               IA-32 boot, interrupts, memory, devices, filesystem adapters
kernel/reunix/            new isolated kernel additions
user/original/            original V7 userland build outputs and source adapters
user/reunix/              new C11 user programs and UDE helpers
gui/ude/                  UDE compositor, window manager, widgets, apps, input
gui/backends/             framebuffer and input backends
include/reunix/           stable C interfaces and version declarations
tests/baseline/           V7 behavior and boot regression tests
tests/ude/                UDE unit, integration, and interaction tests
tools/                    host-side C utilities and reproducible image tooling
docs/                     plans, provenance, architecture, and evidence
```

## Phase 0 — freeze and verify materials

1. Verify every checksum in `docs/MATERIALS_MANIFEST.md`.
2. Preserve `COPYRIGHT`, `usr/release/LICENSE`, `README`, and `RELNOTES` verbatim.
3. Record the exact Git revision of every third-party dependency.
4. Keep `reunix-materials/` ignored; never commit VM disks or upstream archives by accident.
5. Confirm the host prerequisites: Clang/LLVM, LLD, CMake, Make, QEMU i386, xz, unzip, Git, and GitHub CLI.
6. Confirm the source inventory includes `usr/sys`, `usr/boot`, `usr/src/cmd`, `usr/src/libc`, `usr/include`, `usr/lib`, `usr/ucb`, and original `pcc`.

**Exit criteria:** checksums match, licenses are visible, source layers are separated, and the materials manifest is reproducible.

## Phase 1 — original V7 and V7/x86 baseline

1. Boot the supplied V7/x86 ISO or reference disk in QEMU.
2. Record the boot prompt, shell prompt, login, shutdown, filesystem, TTY, and process behavior.
3. Run the original commands where present: `sh`, `ls`, `cat`, `cp`, `mv`, `rm`, `mkdir`, `rmdir`, `vi`, `ed`, `grep`, and `find`.
4. Capture the original `/etc/motd`, release version, kernel banner, and available device names.
5. Run `usr/bin/buildall` only inside the native V7 environment or a faithful V7 build environment.
6. Preserve build logs and record failures without modifying the source.

**Exit criteria:** the unmodified baseline boots, the shell works, the original userland is exercised, and a baseline report exists.

## Phase 2 — downstream C11 build boundary

1. Copy source into a downstream build boundary; never edit the pristine snapshot.
2. Convert K&R definitions to ANSI C11 signatures.
3. Add explicit return types and prototypes.
4. Add `void` parameter lists where applicable.
5. Resolve implicit declarations and required integer/pointer conversions.
6. Keep algorithms, data structures, userland behavior, and syscall semantics unchanged.
7. Compile each source group with Clang’s IA-32 target and strict warnings.
8. Compare each modernized command against the original V7 behavior.
9. Record every changed file in `HISTORICAL_CHANGES.md`.

**Exit criteria:** modernized source compiles in its intended freestanding/hosted boundary, and command regression tests pass.

## Phase 3 — IA-32 boot and kernel image

1. Identify the V7/x86 boot entry, linker scripts, startup assembly, interrupt setup, and image format.
2. Reproduce the original kernel image before adding new devices.
3. Keep boot and serial diagnostics working at every step.
4. Add a reproducible image target that emits `reunix-x86.iso` and, where applicable, a disk image.
5. Validate image checksums and boot it from a clean checkout.

**Exit criteria:** a clean build emits a bootable 32-bit x86 image and reaches the original shell.

## Phase 4 — minimum hardware extensions

Implement only the hardware needed for UDE:

1. Framebuffer discovery and validation: address, width, height, pitch, and pixel format.
2. A bounded framebuffer device or existing device extension.
3. Keyboard input integrated with the V7 TTY/input model.
4. Mouse movement and buttons integrated with the event path.
5. Optional timer/clock support using existing time facilities where possible.
6. Serial diagnostics retained for failures.

Each new interface must document its ABI, fallback behavior, tests, and reason an existing call or device was insufficient.

## Phase 5 — UDE core

Build UDE in bounded C modules:

- `gui/ude/main.c` — desktop lifecycle and event loop.
- `gui/ude/compositor.c` — framebuffer composition and damage regions.
- `gui/ude/wm.c` — focus, stacking, movement, resize, minimize, maximize, close.
- `gui/ude/input.c` — keyboard and mouse routing.
- `gui/ude/panel.c` — panel, task list, clock where available, application menu.
- `gui/ude/desktop.c` — wallpaper and working desktop icons.
- `gui/ude/launcher.c` — launches real V7 programs through `fork`/`exec`.
- `gui/ude/terminal.c` — graphical terminal connected to the original `sh`.
- `gui/ude/fileman.c` — filesystem-native browsing and file operations.
- `gui/ude/settings.c` — documented working settings only.

Use a fixed maximum window count initially if V7 memory limits require it. Avoid shared-memory assumptions; use pipes, file descriptors, and bounded buffers.

## Phase 6 — UDE applications

### Graphical terminal

- Start the original `/bin/sh`.
- Preserve shell input/output and exit status.
- Use the actual V7 TTY facilities or the smallest justified TTY extension.
- Support multiple sessions only after one session is correct.

### File manager

- Read actual V7 directory structures and filesystem metadata.
- Do not parse formatted `ls` output as the primary API.
- Preserve permissions and ownership semantics where supported.
- Use original `cp`, `mv`, `rm`, and `mkdir` when that preserves behavior.
- Double-click text files may launch `vi` or `ed` in the graphical terminal.

### Launcher and desktop

- File Manager icon launches the UDE file manager.
- Terminal icon launches the original shell in UDE terminal.
- Text Editor launches original `vi`/`ed` through UDE terminal.
- System Information reports real kernel, image, memory, and device data.
- Settings only exposes implemented controls.

## Phase 7 — GUI dependency integration

1. Start with native C drawing and a minimal font path.
2. Evaluate microui and Nuklear only after their allocator and rendering assumptions are understood.
3. Use stb_truetype/stb_image only as isolated source modules if they compile on V7.
4. Use uthash only where bounded static structures are inadequate.
5. Preserve every third-party license and exact revision.
6. Do not import SDL, X11, Wayland, GTK, Qt, or a modern desktop environment as hidden dependencies; they assume a different kernel/userland model.

## Phase 8 — test strategy

### Host tests

- CMake configure/build.
- CTest smoke tests.
- Strict warnings for new C11 code.
- Image checksum and archive validation.

### Baseline tests

- Boot original V7/x86 image.
- Login and run original shell.
- Exercise original file, process, TTY, and editor commands.
- Compare modernized command output and exit status.

### Kernel tests

- Boot image reaches shell.
- Serial diagnostics survive device initialization.
- Framebuffer bounds and pixel-format tests.
- Keyboard and mouse event tests.
- Process cleanup and no-orphan tests.

### UDE tests

- Create, focus, move, resize, minimize, maximize, and close windows.
- Launch and close terminal sessions.
- Run original `sh` commands through UDE.
- Browse directories and preserve file metadata.
- Copy, move, rename, delete, and create directories.
- Recover cleanly from child-process failure.

## Phase 9 — release artifact

The release pipeline must produce:

```text
dist/reunix-x86.iso
dist/reunix-x86.img        (when disk-image target is supported)
dist/SHA256SUMS
dist/README.txt
dist/LICENSES/
```

The ISO must boot in QEMU with:

```sh
qemu-system-i386 -M pc -m 16M -cdrom dist/reunix-x86.iso -boot d
```

The release README must state the exact source revisions, toolchain versions, QEMU command, login instructions, known limitations, and historical attribution.

## Definition of complete implementation

ReUnix/UDE is ready for a first real-world release when:

- The original V7 kernel and userland remain present and usable.
- The downstream C11 build is reproducible.
- The 32-bit x86 image boots from a clean checkout.
- UDE displays a desktop and accepts keyboard/mouse input.
- UDE launches the original shell and utilities.
- The terminal, file manager, launcher, and window manager work together.
- No required feature depends on C+, C++, Rust, or an unreviewed modern OS framework.
- All new syscalls or device interfaces are documented and tested.
- Historical changes, licenses, checksums, and source provenance are complete.
- ISO/disk-image artifacts are produced and tested in QEMU.

