# ReUnix acquisition and bring-up plan

This document turns the links in `REUNIX.MD` into a controlled acquisition process. Downloads are kept outside the initial Git history unless their license, size, and provenance are reviewed. Local files live under `reunix-materials/`, which is intentionally ignored by Git.

## Acquired locally

| Material | Source | Local path | SHA-256 / status |
|---|---|---|---|
| V7/x86 source archive | <https://www.nordier.com/v7x86/v7x86-0.8a-all.tar.xz> | `reunix-materials/upstream/v7x86-0.8a-all.tar.xz` | `05236c3635af5cdf1e70bc97b466964fa727e434dd4b80b97d3d85aae84329a7` |
| V7/x86 reference VM | <https://www.nordier.com/v7x86/releases/v7x86-0.8a-vm.zip> | `reunix-materials/upstream/v7x86-0.8a-vm.zip` | `2813bdab1def102a268576c681313cefc423b5b0db45926d34ce3ae7c29c7b43` |
| V7 source browser | <https://www.tuhs.org/cgi-bin/utree.pl?file=V7> | `reunix-materials/upstream/v7-reference.html` | `0600eac50d4b9ccb5bfcfaf925a1e44c0cb6aa8b01870069a131ec7b11141e9e` |
| Research Unix V10 source | <https://github.com/Alhadis/Research-Unix-v10> | `reunix-materials/upstream/research-unix-v10` (fetch with `tools/fetch-v10-source.sh`) | pinned commit `59b9cdae24725c9832d4ff615cf22507d26796f3`; 134 MB `v10/` tree, licensing uncertain, not redistributed |
| Nuklear | <https://github.com/Immediate-Mode-UI/Nuklear> | `vendor/third_party/nuklear` (tracked: `nuklear.h`, `LICENSE`, `PROVENANCE.md`) | pinned at commit `4a6686d7460b1d2d5c4aae0c1e5d5e4c80c82f87`; `nuklear.h` SHA-256 `6c3324b001c13910a46d9b651bc44781cf515c39a4c92b70f587d965060d8eac` |
| stb | <https://github.com/nothings/stb> | `reunix-materials/third_party/stb` | shallow clone; pin commit before use |
| uthash | <https://github.com/troydhanson/uthash> | `reunix-materials/third_party/uthash` | shallow clone; pin commit before use |

## Lineage sources (recorded, not imported)

The project covers the Research Unix and AT&T Unix lineage rather than a
single release. When a task needs another version, prefer the latest
available source and record it here before import:

| Material | Source | Status |
|---|---|---|
| Research Unix V10 | <https://github.com/Alhadis/Research-Unix-v10> | candidate for the V10 track; pin a commit and review provenance/license before import |
| Unix System V (SVR4) | <https://github.com/calmsacibis995/svr4-src> | candidate for System III/IV/V work; pin a commit and review provenance/license before import |

Both belong to the wider lineage track and stay in `reunix-materials/`
until their license and provenance records are accepted; they are not part
of the current Microwindows desktop branch.

## Unavailable link

The listed klib URL (`https://github.com/WangYicheng/klib`) returned GitHub `Repository not found` on 2026-12-07. Do not substitute an unverified library; the initial GUI should avoid this dependency.

## Phased plan

1. Install Clang/LLVM with IA-32 and LLD support, CMake, Make, `xz`, `unzip`, QEMU i386 emulation, Git, and `gh`.
2. Inspect the V7/x86 archive and notices, preserve an untouched snapshot, build it with its documented toolchain, and boot the supplied VM under QEMU.
3. Record boot, serial, display, filesystem, shell, and utility baseline behavior before modernization.
4. Identify boot entry, linker scripts, IA-32 assembly, device tables, syscall entry, and userland boundaries.
5. Add C11 compatibility only in downstream copies or patches; preserve original sources and document every change.
6. Add the smallest framebuffer, keyboard, and mouse interfaces compatible with V7's device model.
7. Build the Microwindows Nano-X desktop above the real Unix userland: terminal using `sh`, file manager using filesystem interfaces, then window manager and launcher.
8. Validate from a clean checkout in QEMU and publish checksums, test evidence, and historical deviations.

