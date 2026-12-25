# ReUnix verification report

```text
commit sha:      e1618303eb1c3b6ddb5af97273b51bea51cd72ae
branch:          feat/verification-pipeline
toolchain:       Homebrew clang version 23.1.8; cmake version 4.5.1; Homebrew LLD 23.1.8 (compatible with GNU linkers)
target arch:     Darwin arm64 host / i386 guest
qemu version:    QEMU emulator version 11.2.0
qemu config:     -M pc -m 1024 -rtc base=utc -display none -serial stdio -monitor none (per tests/*/run-qemu-*.sh; memory matrix varies -m)
config:          clean=1 sysv=1 manifest=tests/suites.manifest build_dir=build
test command:    sh tools/verify-all.sh
started:         2026-12-25T07:53:04Z
finished:        2026-12-25T08:32:23Z (2359s)
exit code:       1
output:          /Users/haseeb-mir/.capy/worktrees/jam_01MANW0QDSJD2ZSDWTA3NSV3R8/reunix/tests/reports/verify-e1618303eb1c3b6ddb5af97273b51bea51cd72ae
artifact sha256: d6b34ec940a39cbc38b4efb2a73b2b2004a09e5c398ba4739651aa694c22c0d3 (152764416 bytes; build-x86/reunix-0.0.4-x86.img)
totals:          PASS=43 FAIL=1 SKIP=0 UNSUPPORTED=0 BLOCKED=0 NOT_RUN=0
```

## Facet summary

| Facet | PASS | FAIL | SKIP | UNSUPPORTED | BLOCKED | NOT_RUN |
| --- | --- | --- | --- | --- | --- | --- |
| host | 4 | 0 | 0 | 0 | 0 | 0 |
| provenance | 1 | 0 | 0 | 0 | 0 | 0 |
| coverage | 1 | 0 | 0 | 0 | 0 | 0 |
| build | 2 | 0 | 0 | 0 | 0 | 0 |
| boot | 1 | 0 | 0 | 0 | 0 | 0 |
| kernel | 13 | 1 | 0 | 0 | 0 | 0 |
| userland | 2 | 0 | 0 | 0 | 0 | 0 |
| desktop | 1 | 0 | 0 | 0 | 0 | 0 |
| networking | 2 | 0 | 0 | 0 | 0 | 0 |
| memory | 1 | 0 | 0 | 0 | 0 | 0 |
| process | 1 | 0 | 0 | 0 | 0 | 0 |
| filesystem | 1 | 0 | 0 | 0 | 0 | 0 |
| drivers | 7 | 0 | 0 | 0 | 0 | 0 |
| security | 2 | 0 | 0 | 0 | 0 | 0 |
| auth | 1 | 0 | 0 | 0 | 0 | 0 |
| sysv | 3 | 0 | 0 | 0 | 0 | 0 |
| **TOTAL** | 43 | 1 | 0 | 0 | 0 | 0 |

## Suite results

| Suite | Facet | Tier | Status | Seconds | Detail |
| --- | --- | --- | --- | --- | --- |
| host-build | host | host | **PASS** | 6 | ok |
| host-ctest | host | host | **PASS** | 21 | ok |
| host-make-test | host | host | **PASS** | 2 | ok |
| host-provenance | provenance | host | **PASS** | 0 | ok |
| host-manifest-check | host | host | **PASS** | 0 | ok |
| host-coverage | coverage | coverage | **PASS** | 25 | ok |
| meta-kernel-build | build | meta | **PASS** | 5 | ok |
| meta-image-build | build | meta | **PASS** | 17 | ok |
| boot-test | boot | qemu | **PASS** | 21 | ok |
| kernel-dbus | kernel | qemu | **FAIL** | 91 | exit 1; qemu-system-i386: terminating on signal 15 from pid 52536 (<unknown process>)  |
| kernel-dlopen | kernel | qemu | **PASS** | 90 | ok |
| kernel-elf32 | kernel | qemu | **PASS** | 91 | ok |
| kernel-glib-cairo | kernel | qemu | **PASS** | 94 | ok |
| kernel-gtk3 | kernel | qemu | **PASS** | 94 | ok |
| kernel-kcore | kernel | qemu | **PASS** | 76 | ok |
| kernel-libdbus | kernel | qemu | **PASS** | 94 | ok |
| kernel-mmap | kernel | qemu | **PASS** | 91 | ok |
| kernel-os-services | kernel | qemu | **PASS** | 91 | ok |
| kernel-panic | kernel | qemu | **PASS** | 31 | ok |
| kernel-poll | kernel | qemu | **PASS** | 90 | ok |
| kernel-ptinterp | kernel | qemu | **PASS** | 92 | ok |
| kernel-pty | kernel | qemu | **PASS** | 90 | ok |
| kernel-thread | kernel | qemu | **PASS** | 91 | ok |
| kernel-sysroot-posix | userland | qemu | **PASS** | 94 | ok |
| kernel-x11-fb | desktop | qemu | **PASS** | 94 | ok |
| networking-af-inet | networking | qemu | **PASS** | 93 | ok |
| networking-af-unix | networking | qemu | **PASS** | 90 | ok |
| memory-matrix | memory | qemu | **PASS** | 111 | ok |
| process-model | process | qemu | **PASS** | 16 | ok |
| filesystem-suite | filesystem | qemu | **PASS** | 51 | ok |
| drivers-console | drivers | qemu | **PASS** | 12 | ok |
| drivers-disk | drivers | qemu | **PASS** | 12 | ok |
| drivers-fb | drivers | qemu | **PASS** | 19 | ok |
| drivers-kbd | drivers | qemu | **PASS** | 16 | ok |
| drivers-mouse | drivers | qemu | **PASS** | 35 | ok |
| drivers-pty | drivers | qemu | **PASS** | 11 | ok |
| drivers-rtc | drivers | qemu | **PASS** | 2 | ok |
| security-kernel-guard | security | qemu | **PASS** | 90 | ok |
| security-acceptance | security | qemu | **PASS** | 122 | ok |
| auth-acceptance | auth | qemu | **PASS** | 130 | ok |
| userland-qemu | userland | qemu | **PASS** | 47 | ok |
| sysv-track-tooling | sysv | sysv | **PASS** | 0 | ok |
| sysv-unixware-media | sysv | sysv | **PASS** | 2 | ok |
| sysv-svr4v21-media | sysv | sysv | **PASS** | 0 | ok |

Exit code: **1** (elapsed 2359s).

Coverage report: [tests/reports/coverage-e1618303eb1c3b6ddb5af97273b51bea51cd72ae.txt](../coverage-e1618303eb1c3b6ddb5af97273b51bea51cd72ae.txt)
regions: 61.42%   functions: 84.72%   lines: 62.05%   branches: 47.44%
regions: 50.48%   functions: 62.63%   lines: 53.75%   branches: 40.67%
functions tracked: 990; uncovered (0% lines in every binary): 275

Logs: /Users/haseeb-mir/.capy/worktrees/jam_01MANW0QDSJD2ZSDWTA3NSV3R8/reunix/tests/reports/verify-e1618303eb1c3b6ddb5af97273b51bea51cd72ae/logs/
