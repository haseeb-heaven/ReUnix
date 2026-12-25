# Single UNIX Specification Conformance Matrix

Assessment date: 2026-12-25/26. Target: ReUnix V7 IA-32 guest built from
`develop` commit `0cba1c3` (same run as `POSIX_CONFORMANCE_MATRIX.md`).

**Applicable baseline:** Single UNIX Specification Version 4 / POSIX.1-2017,
Base Specifications Issue 7 — the only specification currently backing a
certifiable UNIX mark (UNIX V7). SUSv5 / POSIX.1-2024 / ISO/IEC/IEEE 9945:2026
is published but has no approved UNIX certification mode yet
(see `CERTIFICATION_TARGET.md`).

Statuses below use only measured results: **PASS** (executed probe passed),
**FAIL** (executed probe failed), **UNSUPPORTED** (interface absent from target
sysroot or not present in the image), **NOT TESTED** (not exercised by this
run; never counted as passing). A function name existing is not treated as
conformance.

**Verdict: ReUnix is not SUS conformant and is not UNIX certified.** A large
share of mandatory SUSv4 interfaces and shell utilities is absent or has
semantic defects.

## 1. Mandatory requirement areas (UNIX V7 product standard)

| Area | SUSv4 requirement (summary) | Evidence from the ReUnix run | Status |
| --- | --- | --- | --- |
| Internationalised System Calls and Libraries Extended V4 (VSX4/VSX5) | Full POSIX.1-2017 system interface set incl. signals, job control, terminal control, SysV IPC, realtime, threads option as applicable | 127-probe subset: 85 PASS / 18 FAIL / 24 UNSUPPORTED; only a subset of mandatory base interfaces exists. Missing `<termios.h>`, `<sys/ipc.h>`, `<sys/select.h>`, `<netdb.h>`, `<wchar.h>`; no sigaction, pthread_create, setenv, symlink, fcntl locks, getaddrinfo, realtime clocks | **Not conformant** |
| Commands and Utilities V5 (VSC5) | POSIX shell and mandated utilities, options and exit codes | Shell probes: 17 PASS / 11 FAIL; utilities: 32 PASS / 2 FAIL / 4 UNSUPPORTED; `$(...)`, arithmetic expansion, `${var:-…}`, `${#var}`, `#`/`%` expansions, functions, `command -v`, noclobber, pipeline status fail; `grep -E` and `od` fail; `getconf`, `locale`, `mkfifo`, `env` absent | **Not conformant** |
| C Language V2 | Validated ISO C compiler and C library behaviour on the target | Target build uses clang for cross-compilation; the guest image has original V7 `/bin/cc` (K&R C) and no validated ISO C compiler/test report; libc is a minimal freestanding subset (C99 stdint/snprintf probes pass, but no full headers) | **Not demonstrated** |
| Internationalised Terminal Interfaces V2 | termios, PTY management, job control, terminal databases | Private `/dev/ptym*`/`/dev/ptys*` device nodes work (PASS), but `tcgetattr`, `posix_openpt`, `tcsetpgrp`, `<termios.h>` are absent (UNSUPPORTED) | **Not conformant** |

## 2. Additional / conditional areas

| SUS area | ReUnix measured state |
| --- | --- |
| XSI extensions | No XSI test passed. `<sys/ipc.h>`, `<ulimit.h>`, `<sys/resource.h>` absent; `xsi_headers` probe UNSUPPORTED; utilities such as `getconf` absent |
| Required C interfaces and headers | Limited header set in `os/user/sysroot/include`: `unistd.h`, `fcntl.h`, `signal.h`, `sys/stat.h`, `sys/mman.h`, `sys/socket.h`, `poll.h`, `pthread.h` (partial), `dirent.h`, `time.h`, `locale.h`, `limits.h`. Missing SUS-required headers include `termios.h`, `sys/select.h`, `sys/ipc.h`, `sys/msg.h`, `sys/sem.h`, `sys/shm.h`, `netdb.h`, `wchar.h`, `inttypes.h`, `sys/resource.h`, `ulimit.h`, `sys/mman.h` extensions, many others |
| System interfaces | Present: fork/exec/wait, file I/O, stat/fstat, chmod, mmap/munmap/mprotect, pipes, AF_UNIX sockets, AF_INET loopback sockets, poll (with defects), access, dup/dup2 (dup2 fails), getenv; mutex/cond/TLS. Missing/failing: signals API, process groups/sessions, dup2 semantics, opendir/readdir, path `/./`/`/../`, poll timeouts, setenv/unsetenv, link/symlink, mkfifo, fcntl, select, SysV IPC, getaddrinfo, termios/job control, pthread_create/join/rwlock, clock_gettime, wide-character interfaces, locale fallback |
| Shell and utilities | See section 1; POSIX shell conformance not achieved. Original V7 utilities perform basic operations (32/36 present and functional in the probe set), but POSIX options/behaviour and many standalone utilities are missing |
| Networking interfaces | Loopback AF_INET TCP and UDP probes PASS; AF_UNIX socket/bind/accept/socketpair PASS. `getaddrinfo` absent; no external networking or full protocol stack demonstrated in this image run (`-nic none`) |
| Terminal interfaces | PTY devices exist; POSIX terminal interfaces absent (termios, posix_openpt, job control) |
| Thread interfaces | Only pthread_mutex/cond/TLS primitives exist (PASS); no `pthread_t`, `pthread_create`, `pthread_join`, rwlocks. Existing "thread test" in the project uses `fork` + shared mmap, not threads |
| Realtime interfaces | ASYNCHRONOUS/timers/clock_gettime absent (probe UNSUPPORTED); not present |
| Dynamic linking and loading | `dlopen`/`dlsym`/`dlclose` work in the guest (PASS); a single local shared object test, not full SUS dynamic-linking semantics |
| Internationalisation and localisation | `setlocale("C")` works; unsupported locale is wrongly accepted (FAIL); `nl_langinfo` returns a fixed string; wide-character and iconv interfaces absent |
| Required headers and constants | Partial; missing multiple mandatory headers listed above; no `_POSIX_VERSION` via `getconf` (utility absent) |
| Required application behaviour | Not established: error semantics, EINTR, fork/exec corner cases, signal masks, FD flags, etc. are only partially probed |

## 3. Status summary

| Question | Answer |
| --- | --- |
| Tested with an authorized SUS test suite? | No |
| Mandatory areas demonstrated conformant? | 0 of 4 product-standard areas |
| Partial capabilities present? | Basic process/file/memory/IPC/loopback-socket subset, dynamic loading, some utilities |
| Certified? | **No** — not certified UNIX, not certified POSIX |

The detailed requirement-by-requirement gap plan is in
`UNIX_CERTIFICATION_ROADMAP.md`. The project's C probes are an engineering
measurement, not a substitute for VSX-PCTS2016/VSC-PCTS2016 or the Northwood
suites.
