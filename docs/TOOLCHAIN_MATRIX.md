# 32-bit x86 toolchain readiness

## Host tools verified

| Tool | Current host status | Role |
|---|---|---|
| Clang/LLVM | 23.1.6; reports x86 and x86-64 targets | C11 cross/freestanding compilation |
| LLD | 23.1.6 | IA-32 ELF linking where applicable |
| CMake | 4.4.5 | ReUnix host/build orchestration |
| Make | installed | V7 and ReUnix makefiles |
| QEMU | 11.1.4; `qemu-system-i386` | 32-bit x86 boot and integration tests |
| XZ / unzip | installed | Upstream archive extraction |
| Git / GitHub CLI | installed and authenticated | Source and release management |

## Historical tools and sources

The original V7 mirror contains the V7 `pcc` compiler source. The V7/x86 source bundle contains its assembler, linker, boot code, and native `buildall` procedure. The V7/x86 release notes explicitly state that its compiler source was distributed separately, so the original V7 `pcc` tree is preserved as the historical compiler reference rather than silently replacing it with Clang.

## Readiness boundary

The host has enough tooling to begin a 32-bit x86 cross-build and QEMU bring-up. The original native V7 build still must run inside the V7 image or a reconstructed V7-compatible build environment; a host CMake pass is not evidence that the historical kernel is compiled.

