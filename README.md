# ReUnix

![ReUnix logo](assets/reunix-logo.svg)

ReUnix is a research project to preserve the spirit and behavior of Research Unix Version 7 while building a small modern graphical desktop environment for IA-32. The historical foundation is Unix V7 by Dennis M. Ritchie and Ken Thompson; ReUnixUI, its drivers, modernization work, and all new components are developed separately and are not attributed to them.

## Current status

This repository contains the initial pure-C11 foundation, documentation, build checks, and project governance. The complete V7/x86 import, boot baseline, and ReUnixUI implementation are planned phases. No GUI or kernel replacement is claimed by this bootstrap.

## Project direction

- Preserve the V7 process, filesystem, TTY, shell, utilities, and programming model.
- Use Robert Nordier's V7/x86 as the planned IA-32 source foundation after its source and licensing are reviewed.
- Add graphical facilities above the existing userland rather than replacing `sh`, `ls`, `cp`, `mv`, `rm`, `vi`, or `ed`.
- Keep historical source snapshots and change records reviewable.
- Use C11 for new and modernized C code; use IA-32 assembly only where the target requires it.

## Build the foundation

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
Architecture: IA-32
```

## Roadmap

1. Import and document the pristine V7/x86 baseline.
2. Build and boot the unmodified baseline under QEMU.
3. Establish the IA-32 framebuffer, keyboard, mouse, and diagnostics interfaces.
4. Add ReUnixUI windowing, terminal, file manager, launcher, and desktop components.
5. Validate historical behavior and document every justified deviation.

## Attribution

ReUnix pays tribute to Dennis M. Ritchie and Ken Thompson, whose work on Unix established the historical foundation this project studies. See [THIRD_PARTY.md](THIRD_PARTY.md) and [HISTORICAL_CHANGES.md](HISTORICAL_CHANGES.md) for the attribution and preservation policy.

## License

New ReUnix code is released under the MIT License. Historical Unix source and third-party components retain their own notices and licenses; they are not relicensed by this repository.

