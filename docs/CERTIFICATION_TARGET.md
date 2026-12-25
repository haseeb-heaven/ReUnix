# Certification Target — POSIX, SUS and UNIX Product Standard

Assessment date: 2026-12-25/26. Sources are the official The Open Group / IEEE /
ISO pages cited inline, read while preparing issue #63.

ReUnix targets two separate questions that must not be conflated:

1. **POSIX conformance** — interface and behaviour conformance to an edition of
   IEEE Std 1003.1.
2. **UNIX certification** — the right to use the UNIX trademark, granted only
   after passing The Open Group's product-standard test campaign and
   registering the product.

Passing POSIX tests alone does **not** qualify a product for UNIX certification.

## 1. Specification editions in force

| Specification | Identity | Status observed |
| --- | --- | --- |
| IEEE Std 1003.1-2017 | The Open Group Base Specifications, Issue 7; core of Single UNIX Specification Version 4 (SUSv4); ISO/IEC 9945:2009 + TC1 | Still the specification behind the current UNIX V7 certifiable product standard |
| IEEE Std 1003.1-2024 | The Open Group Base Specifications, Issue 8; core of Single UNIX Specification Version 5 (SUSv5); adopted as ISO/IEC/IEEE 9945:2026 (published 2026-03-18) | Published (SUSv5 January 2025); **no UNIX certification mode approved yet** |

Sources:

- The Open Group, *The Single UNIX Specification — An Introduction*:
  <https://www.unix.org/overview.html> (states SUSv5 (2024) is the latest
  iteration and its core is POSIX.1-2024).
- The Open Group Base Specifications Issue 8:
  <https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/mindex.html>
  (POSIX.1-2024 = IEEE Std 1003.1-2024 = Issue 8).
- ISO/IEC/IEEE 9945:2026:
  <https://www.iso.org/standard/91911.html> (Edition 2, 2026-03).
- The Open Group Northwood datasheet:
  <https://www.opengroup.org/openbrand/testing/info/Northwood_datasheet.html>
  (SUSv4 = Issue 7 = IEEE 1003.1-2013; Northwood suites support UNIX V7).

## 2. Applicable UNIX Product Standard

The current certifiable UNIX mark is **UNIX V7** (The Open Group publication
X1201), the mark for systems conforming to Version 4 of the Single UNIX
Specification (Base Specifications Issue 7 / POSIX.1-2017), including approved
Technical Corrigenda.

- The Open Group, *UNIX V7 Product Standard*:
  <https://publications.opengroup.org/x1201>.
- Open Brand registration listing:
  <https://www.opengroup.org/openbrand/register/xv7m0.htm> — "The UNIX V7
  Product Standard is the mark for systems conforming to Version 4 of the
  Single UNIX Specification. This Product Standard includes the following
  mandatory Product Standards: Internationalized System Calls and Libraries
  Extended V4, Commands and Utilities V5, C Language V2, and Internationalized
  Terminal Interfaces V2."
- The Open Group, *Guide to UNIX V7 Certification* (Issue 1.0, May 2015,
  reviewed November 2024):
  <https://www.opengroup.org/openbrand/docs/UNIXV7_Certification_Guide.html>.

No UNIX V8 product standard appears in the current Open Group certification
materials. The Open Group's test-suite applicability table lists "UNIXV8 mode
not yet certification approved" for VSX4/VSX5 and VSC5
(<https://www.opengroup.org/openbrand/testing/dates.html>, read December 2026).

**Exact applicable target for ReUnix today:** POSIX.1-2017 / SUSv4 / Base
Specifications Issue 7, tested in **UNIX V7 mode** with the Northwood test
suite family. Alignment with POSIX.1-2024 / SUSv5 / Issue 8 is a future track
once the UNIXV8 certification mode is approved.

## 3. Applicable test campaign

For UNIX V7 certification, The Open Group's *UNIX V7 Testing Checklist*
(<https://www.opengroup.org/openbrand/testing/checklist/uV7brand.html>) lists
the constituent Product Standards and test suites:

- Internationalised System Calls & Libraries Extended V4 — VSX4, VSX5, VSU5
- Commands & Utilities V5 — VSC5
- C Language V2 — a validated C compiler suite (CVSA / Plum Hall CVS)
- Internationalised Terminal Interfaces V2 — part of the campaign
- Threads — VSTH
- Realtime — VSRT
- Optional RBAC — VSRBAC

Current Northwood test-suite releases listed on the applicability page
(<https://www.opengroup.org/openbrand/testing/dates.html>) as of December 2026:

| Suite | Version | Approved modes |
| --- | --- | --- |
| VSX4 | 4.8.1NW | UNIX03, UNIXV7 |
| VSX5 | 5.4.1NW | UNIX03, UNIXV7 |
| VSC5 | 5.4.1NW | UNIX03, UNIXV7 |
| VSTH | 5.6.1NW | UNIX98, UNIX03, UNIXV7 |
| VSRT | 5.5.1NW | UNIX98, UNIX03, UNIXV7 |
| VSU5 | VSU5.3.21NW | UNIX95, UNIX98, UNIX03, UNIXV7 |
| VSRBAC | 1.2 | UNIX V7 |

The Northwood suites require VSXgen 4.9 or later (VSX4/VSX5 require VSXgen 5.1
or later). UNIX V7 mode was approved on 5 October 2016.

For the **POSIX Certified by IEEE and The Open Group** program (no UNIX
trademark), the applicable system-interface suite is **VSX-PCTS2016** and the
commands/utilities suite is **VSC-PCTS2016**, with the older VSX-PCTS2003 and
VSC-PCTS2003 applicable to POSIX.1-2003-era claims:

- <https://www.opengroup.org/testing/testsuites/vsxpcts2016.htm> — covers IEEE
  POSIX 1003.1-2017 System Interfaces; The Open Group states the suite is
  available at no fee to organizations submitting products for certification,
  and offers open-source projects a **twelve-month free license** via
  conformance-at-opengroup.org.

## 4. Certification process and costs observed

From the *Guide to UNIX V7 Certification* and Open Brand *Fee Schedule*
(<https://www.opengroup.org/openbrand/Brandfees.htm>, page revised 2003):

1. Sign the Open Brand Trademark License Agreement (TMLA) and royalty
   agreement; TMLA fee US$2,500 and annual license fee US$1,000 per the
   published schedule (royalty buy-out bands also apply to the Core Program;
   the UNIX program has additional annual fees based on shipments).
2. Submit a test campaign definition form (UNIXV7-tcd) before the campaign.
3. Complete Product Standard registration applications — UNIX V7 plus each
   constituent Product Standard; registration fee US$800 per Product Standard
   (annual renewal US$400, amendment US$400).
4. Submit Conformance Statements through the Open Group CSQ system and the
   signed test-report pages (vrpt) from each suite; test results, journals and
   explanations of any failures are reviewed by The Open Group.
5. Pay applicable fees, complete certification, and register the product.
6. Only then may the supplier use the UNIX trademark and Open Brand mark for
   the certified product. Both parties may appeal adverse decisions.

## 5. Consequence for ReUnix

- ReUnix is **not certified** by The Open Group and has not run an authorized
  test suite. No UNIX mark may be claimed.
- The correct target statement for ReUnix today is "aiming at
  POSIX.1-2017 / SUSv4 (UNIX V7)" — not "SUSv5 certified" or "UNIX certified".
- The project's own C conformance probes in `tests/conformance/` are an
  engineering measurement only and are not a substitute for the authorized
  VSX-PCTS2016/VSC-PCTS2016 or Northwood campaigns.
