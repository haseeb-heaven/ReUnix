# UNIX Certification Roadmap and POSIX.1-2017 Gap Analysis

Assessment date: 2026-12-25/26. Baseline: ReUnix V7 IA-32 guest, commit
`0cba1c3`; results in `docs/evidence/posix-conformance/results.json`.

Target selected in `CERTIFICATION_TARGET.md`: **POSIX.1-2017 / SUSv4 / Base
Specifications Issue 7**, **UNIX V7 Product Standard** mode, with The Open
Group Northwood suites (VSX4, VSX5, VSC5, VSTH, VSRT, VSU5, optional VSRBAC).
SUSv5 / POSIX.1-2024 / ISO/IEC/IEEE 9945:2026 has no approved UNIX
certification mode yet and is a later alignment step.

ReUnix is **not certified** and must not claim UNIX certification or POSIX
conformance until an authorized campaign is passed and The Open Group
registers the product.

## 1. Gap analysis ordered by effort

Effort is an engineering estimate, not a schedule promise. "S" = days,
"M" = weeks, "L" = months, "XL" = multi-month redesign.

| Order | Gap (observed in this run) | Required work | Effort |
| ---: | --- | --- | --- |
| 1 | Confirmed functional defects: `dup2` fails (EBADF), `opendir(".")` fails (ENOENT), `/./` and `/../` path resolution fails, `poll` timeouts wrong, unsupported locale accepted, `grep -E` and `od` fail | Fix the shim/kernel wrappers and utilities; add regression tests to `tests/conformance/` and wire into CI | S |
| 2 | Missing thin userland wrappers whose underlying V7 facility exists: `link` (V7 link syscall exists), `rmdir`, `getcwd`, `setenv`/`unsetenv`, `getpgrp`/`setpgid`/`setsid` (kernel process-group support needed), `access` error paths | Extend `os/user/posix_shim.c` and headers; kernel support where absent; verify with the conformance suite | S–M |
| 3 | Missing headers/constants: `<termios.h>`, `<sys/select.h>`, `<sys/ipc.h>`, `<sys/msg.h>`, `<sys/sem.h>`, `<sys/shm.h>`, `<netdb.h>`, `<wchar.h>`, `<inttypes.h>`, `<sys/resource.h>`, `<ulimit.h>` and POSIX feature-test macros | Add standards headers and complete sysroot type/constant definitions | M |
| 4 | POSIX shell gap: `$(...)`, arithmetic expansion, `${var:-word}`, `${#var}`, `${var#pat}`, `${var%pat}`, functions, `set --`, `command -v`, `set -C`, pipeline exit status | Extend the preserved V7 shell or provide a POSIX-conformant C11 shell while keeping the historical V7 shell available; keep changes documented | M–L |
| 5 | Threading: no `pthread_t`/`pthread_create`/`pthread_join`/rwlocks; current "threads" use `fork` + shared mmap | Add kernel-supported threads (clone-like syscall or kernel thread scheduling) and a real POSIX threads library, or conclude that threads are outside the achievable baseline and document that gap | L |
| 6 | Filesystem semantics: symlinks, FIFOs, fcntl record locking, directory streams, path handling, POSIX permission semantics | Extend V7 filesystem/kernel and shim; add dir stream and locking implementation | L |
| 7 | POSIX signals: `sigaction`, signal masks, `raise`, reliable signal semantics; process groups/sessions/job control | Kernel signal and process-group work plus shim | L |
| 8 | SysV IPC (msg/sem/shm) and `select()` | Kernel syscalls/emulation + libc wrappers (V7 has no native SysV IPC) | L |
| 9 | Terminal: `termios`, `posix_openpt`, `grantpt`/`unlockpt`/`ptsname`, job control, terminal databases | Build termios abstraction over V7 tty/PTY devices; wire PTY devices to POSIX names | L |
| 10 | Networking beyond loopback: `getaddrinfo`, socket API completeness, TCP/IP stack and drivers | Full network stack + DNS resolver + socket interface; currently only AF_UNIX and loopback AF_INET are demonstrated | XL |
| 11 | Realtime interfaces (`clock_gettime`, timers, signals) | Kernel timers + libc; needed where SUS requires realtime interfaces | L |
| 12 | Internationalisation: real locales, wide characters, iconv, `nl_langinfo` correctness | Locale and wide-character library; large library surface | XL |
| 13 | Utilities and C compiler: add `getconf`, `locale`, `mkfifo`, `env`; POSIX options for utilities; validated ISO C compiler (C Language V2) on the target | Implement missing utilities in C11, fix `grep -E`/`od`, and provide a validated C compiler environment/test report | M–L |
| 14 | Authorized test campaign | Obtain the test suites and run them on the target hardware/configuration; fix every failure raised by the real suites | L + external effort |

## 2. Ordered execution plan

1. **Stabilise the measured baseline (S):** fix item 1 and add all new probes to
   CI (`tests/conformance/runner/run-conformance.sh --baseline`).
2. **Close the cheap interface gaps (S–M):** items 2–3; re-run conformance and
   publish the updated scorecard.
3. **Shell and utility conformance (M–L):** items 4 and 13 utility work.
4. **Kernel-dependent POSIX surface (L):** items 5–9, 11 in whichever order the
   product scope requires.
5. **SUSv4 completeness and authorized testing (L+):** items 10, 12, 14.
6. **Then consider SUSv5 alignment** once Open Group approves a UNIXV8 mode.

## 3. Formal certification preparation checklist

From the *Guide to UNIX V7 Certification* and the *UNIX V7 Testing Checklist*
(see `CERTIFICATION_TARGET.md` for URLs):

- [ ] **Product description** — name, version, supported hardware
  (IA-32 PC / QEMU configuration), software configuration, documentation set.
- [ ] **Product Standard selection** — UNIX V7 plus constituent Product
  Standards: Internationalised System Calls and Libraries Extended V4,
  Commands and Utilities V5, C Language V2, Internationalised Terminal
  Interfaces V2 (optional RBAC).
- [ ] **Trademark and agreements** — Open Brand Trademark License Agreement
  (TMLA) and royalty agreement; Open Brand fees per the published schedule
  (TMLA US$2,500, annual licence, per-standard registration US$800, annual
  renewal US$400; independent of any laboratory fees).
- [ ] **Test campaign definition** — submit the UNIXV7 test campaign
  definition form before testing.
- [ ] **Test suite selection** — current Northwood suites in UNIX V7 mode:
  VSX4 4.8.1NW, VSX5 5.4.1NW, VSC5 5.4.1NW, VSTH 5.6.1NW, VSRT 5.5.1NW,
  VSU5 5.3.21NW, optional VSRBAC 1.2; validated C compiler suite for C
  Language V2 (CVSA or Plum Hall).
- [ ] **Conformance Statements** — complete the constituent CSQs via the Open
  Group CSQ system.
- [ ] **Test journals and result explanations** — run on the actual ReUnix
  target (not the Linux/macOS host), retain full journals and signed `vrpt`
  summary pages, and explain any failures or waivers.
- [ ] **Certification review and registration** — The Open Group reviews the
  submission, grants certification, and the product is registered; only then
  may the UNIX mark be used.
- [ ] **Renewals/updates** — follow renewal and certified-product-update
  procedures for later releases.

For open-source projects, The Open Group offers a 12-month free licence for
the POSIX test suites via conformance-at-opengroup.org (as stated on the
VSX-PCTS2016 page); a corporate sponsor may be required for the UNIX
certification programme — contact The Open Group first.

## 4. Not done in this change

- No official Open Group test suite was obtained or run.
- The Sortix `os-test` integration requested in the issue comment is a
  follow-up; it is an engineering benchmark and must remain separate from
  formal POSIX/SUS certification.
- No claim of certification, registration, or trademark use is made.
