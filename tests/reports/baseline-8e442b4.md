# ReUnix test baseline — 2026-12-25

```text
commit sha:      8e442b46e4600adbf13eaa76da4b8279f077fa6f
branch:          feat/test-baseline (from feat/mate-att-unix @ 8e442b46e)
toolchain:       Homebrew clang 23.1.8; Homebrew LLD 23.1.8; cmake 4.5.1; ctest 4.5.1
target arch:     host arm64-apple-darwin27.2.0 / guest target i386 (IA-32)
qemu version:    QEMU emulator version 11.2.0 (installed during this run)
qemu config:     n/a — image build-x86/reunix-0.0.4-x86.img not present
test command:    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
                 cmake --build build --parallel
                 ctest --test-dir build --output-on-failure
                 make test BUILD_DIR=build-make
                 ./tools/verify-provenance.sh
                 sh tests/run-tests.sh all
exit code:       cmake 0, ctest 0, make test 0, verify-provenance.sh 1, run-tests.sh all 1
output:          inline below (raw logs /tmp/ctest.log, /tmp/maketest.log, /tmp/runtests.log on the build host)
artifact sha256: n/a (no disk image or ISO produced)
```

## Totals

`sh tests/run-tests.sh all`:

| Status | Count | Tests |
| --- | --- | --- |
| PASS | 18 | host-build, 16 CTest tests, make-test-vendor |
| FAIL | 1 | provenance-verify |
| SKIP | 0 | — |
| UNSUPPORTED | 0 | — |
| BLOCKED | 17 | all `tests/kernel/run-qemu-*.sh` scripts (image not built) |
| NOT_RUN | 1 | tests/common/test_utrash.c (stale, unwired) |

CTest alone: 16/16 passed in 16.12 s. `make test` passed (`PASS vendor`).

## FAILs

### `tools/verify-provenance.sh` — exit 1

```text
error: untracked or missing files in historical directories:
	userland/v10/include/curses.h
	userland/v10/include/termlib.h
	userland/v10/libcurses/curses.c
	userland/v10/libtermlib/termlib.c
```

Cause: the script diffs `find kernel userland utils shell` against
`vendor/unix-v7/MANIFEST.sha256` without pruning the downstream V10 userland
ports under `userland/v10/`. The C test `tests/vendor/test_v7_sources.c`
already prunes that directory and passes. CI runs `verify-provenance.sh` after
`ctest`, so CI on this tip will fail until the script's find expression is
aligned (owned by the provenance/tools owner, not this test task).

## Mock / tautological / overstated tests

| Test | Finding |
| --- | --- |
| `reunix-info-smoke` | Tautological: only checks that `reunix-info` exits 0; no output assertions. |
| `umonitor-network` | Weak: passes when the backend reports `available = false`; only checks that a status note is non-empty. |
| `svr4-elf` | Tests the host-side parser model in `src/svr4/svr4_elf.c`; that code is not linked into the V7 kernel (kernel build compiles `os/kernel/` only). |
| `svr4-vm` | Tests the host-side VMA bookkeeping model in `src/svr4/svr4_vm.c`; not linked into the V7 kernel. |
| `svr4-ipc` | Tests the host-side socket-table model in `src/svr4/svr4_ipc.c`; not linked into the V7 kernel. |
| `desktop-registry` | Tests a host-side registry table in `src/desktop/app_registry.c`; no OS, shell, or MATE component references it. |
| `tests/common/test_utrash.c` | Stale test for the removed `ude/` subsystem; references headers that no longer exist and is wired to no runner. |

Everything else in the host tier exercises real host-side code (account tools,
25 userland commands, curses subset, `elf2aout`, `v7fs_tool`, provenance
checksums, system-monitor host backends).

## QEMU tier (all BLOCKED)

17 scripts under `tests/kernel/` target real in-guest behavior (mmap, fork,
pty, threads, polling, sockets/AF_INET, ELF32 execution, PT_INTERP dynamic
linking, dlopen, security syscalls, sysroot POSIX, D-Bus/GLib/GTK3/X11).
They are `BLOCKED` because `build-x86/reunix-0.0.4-x86.img` is not built on
this host. The GLib/GTK3/X11/libdbus/sysroot scripts additionally need the
True Unix sysroot and MATE dependency libraries in it.

## Coverage gaps vs canonical layout

| Directory | Status |
| --- | --- |
| `tests/boot/` | missing entirely |
| `tests/kernel/` | QEMU-only coverage; no host unit tests for kernel C modules |
| `tests/memory/` | missing (only `mmap` QEMU script in `kernel/`) |
| `tests/process/` | missing (thread/pty/security scripts live in `kernel/`) |
| `tests/filesystem/` | missing in-OS tests (only host `v7fs_tool` test) |
| `tests/drivers/` | missing |
| `tests/networking/` | missing (socket/inet scripts live in `kernel/`) |
| `tests/security/` | missing directory (`security_guard.c` lives in `kernel/`) |
| `tests/userland/` | host coverage in `commands/`, `v10/`, `tools/`, `vendor/`; no guest userland execution |
| `tests/desktop/` | one host registry test; X11/GTK3/MATE tests live in `kernel/` |
| `tests/integration/` | missing entirely |
| `tests/regression/` | missing entirely |
| `tests/conformance/` | only host-model `tests/svr4/`; no in-guest POSIX/V7 conformance |

## Highest-value end-to-end test to add next

`tests/integration/run-qemu-boot-smoke.sh`: boot the built image headless to
the shell prompt, then inside the guest create a directory and file, read it
back, list it, run a real userland command (`cat`, `ls`), and exit with a
unique success marker. It is the first test that proves the boot chain, V7
filesystem, console/tty, shell, and userland binaries work together; the
existing QEMU scripts assume the image already boots and skip end-to-end proof.
