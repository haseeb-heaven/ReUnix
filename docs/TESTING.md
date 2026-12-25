# ReUnix testing guide

Single entry point: `sh tests/run-tests.sh [host|qemu|all] [--build-dir DIR] [--no-build]`.

`host` (default) configures/builds with CMake, runs every registered CTest test
one by one, runs `make test` (the vendor manifest target), runs
`tools/verify-provenance.sh`, and reports the unregistered `tests/common/test_utrash.c`.
`qemu` runs the scripts under `tests/kernel/run-qemu-*.sh`. `all` runs both tiers.

The runner exits non-zero when any test is `FAIL` (or the host build fails).
`SKIP`, `UNSUPPORTED`, `BLOCKED` and `NOT_RUN` are reported explicitly and never
counted as `PASS`.

## Status semantics

| Status | Meaning |
| --- | --- |
| `PASS` | The test ran and its own assertions returned success. |
| `FAIL` | The test ran and reported failure, or the build failed. |
| `SKIP` | The test deliberately did not execute its body (for example, a conditional block inside a script). Must never be reported as `PASS`. |
| `UNSUPPORTED` | The test targets a capability/environment that is not available or no longer exists and cannot run here. |
| `BLOCKED` | The test needs an external prerequisite that is missing (QEMU, built disk image, cross sysroot, MATE libraries). |
| `NOT_RUN` | The test exists but is not wired to any runner, or the tier was not requested. |

## Tiers and prerequisites

### Host tier (macOS/Linux host, no QEMU)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Additional host checks:

```sh
make test BUILD_DIR=build-make          # vendor manifest + SHA-256 tests
./tools/verify-provenance.sh            # historical tree provenance (CI gate)
```

Host tests build with the host toolchain (Homebrew clang on macOS, GCC/Clang on Linux).
The `cmake -S . -B build` + `ctest` sequence is the same gate CI runs.

### QEMU tier (IA-32 guest)

Prerequisites:

- `qemu-system-i386` (QEMU 11.x tested on macOS host; any recent version)
- built disk image `build-x86/reunix-0.0.4-x86.img` from `tools/build-reunix-image.sh`
- host tools `build/v7fs_tool` and `build/elf2aout`
- for the library/desktop scripts (`glib-cairo`, `gtk3`, `x11`, `libdbus`, `sysroot`):
  the True Unix sysroot from `tools/build-trueunix-sysroot.sh` and, for
  `glib-cairo`/`gtk3`/`x11`/`libdbus`, the corresponding MATE dependency
  libraries present in that sysroot

Run:

```sh
sh tests/run-tests.sh qemu
# or one script directly, e.g.:
sh tests/kernel/run-qemu-mmap-test.sh
```

Each script injects its guest binary with `v7fs_tool`, boots the image headless
(`-display none -serial stdio -monitor none`), and greps a unique success marker
from the serial log. Guest-side test programs live in `os/user/cmd_*.c`; the
security test is compiled from `tests/kernel/security_guard.c` into the guest by
its script.

## Test inventory

### Registered host tests (CTest, 34)

| Test name | Source | Tier | Fidelity |
| --- | --- | --- | --- |
| `reunix-info-smoke` | `src/reunix_info.c` | host | Tautological: only exits 0 after printing; no assertion on the output. |
| `reunix-accounts` | `tests/commands/test_accounts.sh` + host `useradd`/`userdel` | host | Real host-side logic; exercises the ReUnix account tools against a temp `/etc`. |
| `v10-userland-commands` | `tests/commands/test_v10_commands.sh` + host-built commands | host | Real host-side logic for 25 userland commands. `mk`/`cpio`/`compress` blocks only run when those binaries exist in the build dir. |
| `vendor-v7-sources` | `tests/vendor/test_v7_sources.c`, `test_sha256.c` | host | Real provenance/checksum check over the vendored historical trees; SHA-256 against known vectors. |
| `tool-elf2aout` | `tests/tools/test_elf2aout.c` | host | Real host tool run on a synthetic ELF32; asserts a.out header fields. |
| `tool-v7fs` | `tests/tools/test_v7fs_tool.c` | host | Real host tool run on a synthetic V7 filesystem image; put/mknod/ls/cat. |
| `umonitor-cpu` | `system-monitor/tests/test_cpu.c` | host | Host-side logic; delta math is synthetic, update samples the host. |
| `umonitor-memory` | `system-monitor/tests/test_memory.c` | host | Reads real host memory counters. |
| `umonitor-process` | `system-monitor/tests/test_process.c` | host | Reads real host process list plus synthetic sort/filter checks. |
| `umonitor-storage` | `system-monitor/tests/test_storage.c` | host | Reads real host filesystem counters. |
| `umonitor-network` | `system-monitor/tests/test_network.c` | host | Weak: passes even when `available == false` as long as a status note is set. |
| `v10-curses` | `tests/v10/test_curses.c` | host | Real host-side rendering of the in-tree curses subset with termcap output assertions. |
| `svr4-elf` | `tests/svr4/test_svr4_elf.c` | host | Host-side ELF32 parser model in `src/svr4`; not linked into the V7 kernel. |
| `svr4-vm` | `tests/svr4/test_svr4_vm.c` | host | Host-side VMA bookkeeping model in `src/svr4`; not linked into the V7 kernel. |
| `svr4-ipc` | `tests/svr4/test_svr4_ipc.c` | host | Host-side AF_UNIX-style IPC table model in `src/svr4`; not linked into the V7 kernel. |
| `desktop-registry` | `tests/desktop/test_app_registry.c` | host | Host-side registry model in `src/desktop`; not used by the OS or MATE build. |

### Desktop (UDE) host tests

The restored native UDE desktop adds 18 CTest targets (`reunix-version` and
`ude-*`) built from `gui/ude/` and `tests/ude/`. They run on the host through
the `platform_host.c` adapter and cover the compositor, window manager, input
queue, framebuffer, desktop shell, theming/customization, terminal, file
manager, system monitor, trash/restore, and end-to-end desktop flows. See
`tests/ude/README.md` and `docs/DESKTOP_ARCHITECTURE.md`. Verify with:

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The UDE guest binary is cross-compiled with `tools/build-ude.sh`; QEMU desktop
evidence is BLOCKED until the untracked V7/x86 baseline disk image
(`reunix-materials/extracted/v7x86-vm/v7x86-0.8a-vm/hd0.img`) is present.

### Other host checks

| Check | Command | Fidelity |
| --- | --- | --- |
| `make-test-vendor` | `make test` | Duplicate of `vendor-v7-sources` through the Makefile path. |
| `provenance-verify` | `tools/verify-provenance.sh` | Real checksum + untracked-file check on historical trees. Currently FAILs because `verify-provenance.sh` does not exclude `userland/v10/` (the C test does). |
| `tests/common/test_utrash.c` | none | Unwired stale test: its `ude/` headers were removed with the Microwindows desktop. Not compiled by CMake or Makefile. |

### QEMU-tier tests (17 scripts, `tests/kernel/`)

| Script | Guest binary | Success marker | Extra prerequisites |
| --- | --- | --- | --- |
| `run-qemu-dbus-test.sh` | `/usr/bin/dbustest` | `REUNIX_DBUS_IPC_OK` | image |
| `run-qemu-dlopen-test.sh` | `/usr/bin/dltest` | `REUNIX_ELF_DLOPEN_OK` | image, clang, ld.lld |
| `run-qemu-elf32-test.sh` | `/usr/bin/elfhello` | `REUNIX_ELF32_EXEC_OK` | image, `build-x86/elfhello` |
| `run-qemu-glib-cairo-test.sh` | sysroot-compiled glib test | `REUNIX_GLIB_CAIRO_OK` | image, sysroot, glib/cairo/x11 |
| `run-qemu-gtk3-test.sh` | sysroot-compiled gtk test | `REUNIX_GTK3_OK` | image, sysroot, gtk+-3.0 |
| `run-qemu-inet-test.sh` | sysroot-compiled `inettest` | `REUNIX_AF_INET_OK` | image, sysroot |
| `run-qemu-libdbus-test.sh` | sysroot-compiled dbus test | `REUNIX_LIBDBUS_OK` | image, sysroot, dbus-1 |
| `run-qemu-mmap-test.sh` | `/usr/bin/mmaptest` | `REUNIX_MMAP_TEST_OK` | image |
| `run-qemu-os-services-test.sh` | `upkg`/`usvc` in image | `UPKG_VERIFY_OK`, `REUNIX_ELF32_EXEC_OK`, `USVC_EXITED` | image |
| `run-qemu-poll-test.sh` | `/usr/bin/polltest` | `REUNIX_POLL_TEST_OK` | image |
| `run-qemu-ptinterp-test.sh` | `/usr/bin/dyntest` | `REUNIX_PT_INTERP_OK` | image, `build-x86/dyntest`, readelf |
| `run-qemu-pty-test.sh` | `/usr/bin/ptytest` | `REUNIX_PTY_TEST_OK` | image |
| `run-qemu-security-tests.sh` | compiled guest `security_guard` | `SECURITY TESTS PASSED` | image, clang, ld.lld, guest objects |
| `run-qemu-socket-test.sh` | `/usr/bin/socktest` | `REUNIX_AF_UNIX_OK` | image |
| `run-qemu-sysroot-test.sh` | sysroot-compiled `posixtest` | `REUNIX_SYSROOT_POSIX_OK` | image, sysroot |
| `run-qemu-thread-test.sh` | `/usr/bin/threadtest` | `REUNIX_THREAD_TEST_OK` | image |
| `run-qemu-x11-test.sh` | sysroot-compiled x11 test | `REUNIX_XORG_READY`, `REUNIX_X11_CLIENT_OK` | image, sysroot, Xorg, x11 |

These target real in-OS behavior: they boot the V7-derived kernel and issue
syscalls from a guest program. They have not been run in this baseline because
the disk image was not built.

## Gap list vs the canonical test layout

| Directory | Present | Missing |
| --- | --- | --- |
| `tests/boot/` | nothing | boot-to-shell, single-user login, init, console, panic/recovery tests. |
| `tests/kernel/` | 17 QEMU scripts, `security_guard.c` | host unit tests for kernel C modules; only QEMU-gated coverage exists. |
| `tests/memory/` | nothing (`mmap` test lives in `kernel/`) | page allocator, page-table, demand-paging, fork COW, out-of-memory tests. |
| `tests/process/` | nothing (thread/pty/security tests live in `kernel/`) | scheduler, wait/exit, signals, priority, process-table tests. |
| `tests/filesystem/` | nothing (only host `v7fs_tool` test in `tools/`) | in-OS file read/write, create/unlink, directory, permissions, root fs mount tests. |
| `tests/drivers/` | nothing | console, disk, timer, tty, framebuffer driver tests. |
| `tests/networking/` | nothing (socket/inet tests live in `kernel/`) | AF_UNIX/AF_INET socket, loopback, bind/connect, TCP/UDP tests. |
| `tests/security/` | nothing (`security_guard.c` lives in `kernel/`) | dedicated privilege, setuid, path-traversal, account-database tests. |
| `tests/userland/` | `tests/commands/`, `tests/v10/`, `tests/tools/`, `tests/vendor/` | in-guest userland command tests; host coverage is decent. |
| `tests/desktop/` | 1 host registry test | X11, GTK3, MATE session tests (the QEMU scripts currently own these). |
| `tests/integration/` | nothing | image boot + multi-component smoke (shell -> commands -> fs -> network). |
| `tests/regression/` | nothing | regression cases for fixed kernel/security bugs; currently ad hoc QEMU scripts. |
| `tests/conformance/` | `tests/svr4/` (host model only) | POSIX/V7 syscall conformance executed inside the guest. |

## Mandatory report header

Every recorded test run (baseline, CI log, PR evidence) must start with this
header. `QEMU config` lists the exact QEMU flags used; `Output` may point at a
committed log; `artifact sha256` is the SHA-256 of the image/artifact under test,
or `n/a` when no artifact was produced.

```text
commit sha:      <full 40-char git sha>
branch:          <branch name>
toolchain:       <compiler + version; cmake + version; linker>
target arch:     <host arch> / <guest target arch>
qemu version:    <qemu-system-i386 --version, or "not installed">
qemu config:     <exact QEMU command line, or "n/a">
test command:    <exact command(s) run>
exit code:       <exit code of each command>
output:          <path to raw log or inline result>
artifact sha256: <sha256 of disk image/artifact, or "n/a">
```
