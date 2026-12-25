# True Unix Conformance Scorecard

Assessment date: 2026-12-25/26. Repository `haseeb-heaven/reunix`, branch
`develop`, commit `0cba1c3`. The three scores below are **independent** and are
not combined into a single percentage.

## A. Historical authenticity

Measured by source provenance and checksum verification (detailed in
`ATT_UNIX_AUTHENTICITY_AUDIT.md`):

| Measure | Result |
| --- | --- |
| Historical checksum manifest | 1,265 files verified with `shasum -c`: **1,265 OK, 0 failures** |
| Byte-identical TUHS Research Unix V7 files | 377 / 1,265 (29.8%) |
| V7/x86 0.8a modified files | 824 |
| V7/x86 0.8a new IA-32 files | 70 |
| Total V7 lineage source files on disk | 1,269 source files + 4 NOTICE files; 201,938 lines (excl. NOTICE) |
| Kernel line | `kernel/` 80 source files / 15,306 lines incl. notice |
| Userland line | `userland/` 415 source files; `utils/` 743; `shell/` 31 |
| Original V7 programs verified running in guest | 10/10 historical probes PASS (sh, ed, sort, grep, sed, awk, cc, make, ar, csh) |
| ReUnix-authored modern code (separate) | 387 C/asm files, 71,469 lines carrying the `ReUnix project code` header; plus GUI, tests, tools, docs |
| System V source lineage | USL SVR4.2 submodule pinned `fe51183e…` (18,621 files, proprietary/unresolved rights) |
| Non-AT&T Unix kernel/userland base | None found in V7 track; modern additions are not historical Unix |

**Authenticity verdict:** genuine Research Unix V7 / V7x86 source base with
verifiable provenance in the V7 track; the modern layer and desktop are new
ReUnix/third-party code. The System V track is genuine AT&T SVR4.2-derived
material subject to licensing caveats.

## B. POSIX conformance (engineering measurement, not certification)

Measured by `tests/conformance/` running C11 probes in the actual ReUnix guest
(no host mocks); counts are from `docs/evidence/posix-conformance/results.json`:

| Metric | Value |
| --- | ---: |
| Total probes | 127 |
| PASS | **85** |
| FAIL | **18** |
| UNSUPPORTED | **24** |
| NOT_RUN | **0** (all declared probes produced a result or build classification) |
| Pass rate (PASS / all probes) | 66.93% |
| Pass rate (PASS / (PASS + FAIL), excluding UNSUPPORTED) | 82.52% |

Per-category PASS / FAIL / UNSUPPORTED:

| Category | PASS | FAIL | UNSUPPORTED |
| --- | ---: | ---: | ---: |
| process | 5 | 0 | 3 |
| filesystem | 3 | 3 | 5 |
| memory | 4 | 0 | 1 |
| threads | 3 | 0 | 2 |
| ipc | 3 | 1 | 2 |
| networking | 3 | 0 | 1 |
| terminal | 1 | 0 | 3 |
| shell | 17 | 11 | 0 |
| utilities | 32 | 2 | 4 |
| sus (selected areas) | 3 | 1 | 2 |
| xsi | 0 | 0 | 1 |
| historical | 10 | 0 | 0 |
| applications | 1 | 0 | 0 |

**Caveats:** this is a project-authored subset, not VSX-PCTS2016/VSC-PCTS2016;
it does not cover every mandatory POSIX interface; UNSUPPORTED results are
conformance gaps and are not treated as passes; the guest is a root single-user
environment so permission enforcement and full networking were not exercised.

## C. SUS / UNIX readiness

Measured against the applicable product standard (UNIX V7 / SUSv4 /
POSIX.1-2017 constituent standards, see `CERTIFICATION_TARGET.md`):

| Requirement area | Demonstrated? | Notes |
| --- | --- | --- |
| Internationalised System Calls and Libraries Extended V4 | **No** | Core subset only; missing mandatory interfaces and failing semantics found in 18 probes |
| Commands and Utilities V5 | **No** | POSIX shell gaps (11 FAIL); utilities gaps (2 FAIL, 4 UNSUPPORTED) |
| C Language V2 | **No** | No validated ISO C compiler test report on target; sysroot libc is partial |
| Internationalised Terminal Interfaces V2 | **No** | No termios/job control/posix_openpt |
| Optional RBAC | Not assessed | Not present |
| Authorized test suite executed | **No** | No VSX-PCTS2016, VSC-PCTS2016, or Northwood run |
| Certification status | **Not certified** | No TMLA, no Conformance Statement, no product registration |

**Areas demonstrated conformant: 0 of 4 mandatory product-standard areas.**
No SUS/UNIX conformance claim is made. Passing some POSIX tests is not UNIX
certification.

## Bottom line

| Score | Status |
| --- | --- |
| A. Historical authenticity | Strong, verifiable V7 / V7x86 provenance; modern additions clearly separated |
| B. POSIX conformance | 85/127 probes PASS (66.93%); 18 FAIL; 24 UNSUPPORTED — partial, not conformant |
| C. SUS/UNIX readiness | Not conformant; not certified; 0 of 4 mandatory areas demonstrated |
