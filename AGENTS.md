# ReUnix agent instructions

## Project identity

ReUnix is a pure-C project focused on preserving Research Unix V7 while adding UDE (Unix Desktop Environment), a modern IA-32 graphical desktop. The historical foundation is associated with Dennis M. Ritchie and Ken Thompson. Do not imply that they authored UDE, new drivers, modernization work, or other new components.

## Naming

ReUnix is the project. Unix V7 (Research Unix V7) is the historical lineage it preserves.

- Write "ReUnix" for this project, never "ReUnix V7".
- Write "Unix V7" or "Research Unix V7" for the historical system.
- Keep upstream artifact names such as `reunix-v7x86-0.8a.iso` unchanged; they are real filenames, not project names.
- Do not describe the V7 kernel, V7 userland, or the V7/x86 port as "ReUnix".

## Required constraints

- New code must be C11. Do not add C++, Rust, Python, JavaScript, or another implementation language.
- Preserve historical source and licensing notices verbatim.
- Keep pristine historical inputs separate from downstream changes, preferably under `vendor/`.
- Record every historical behavior change in `HISTORICAL_CHANGES.md`.
- Prefer drivers, adapters, and new files over invasive edits to historical code.
- Target IA-32 first; do not silently change the architecture to x86-64.
- The current bring-up track is 32-bit x86 only; do not add ARM, x86-64, or architecture abstraction work yet.
- Do not claim a feature is bootable or functional until it has been tested in the documented environment.

## Repository layout

- `kernel/` — Original V7 Unix Code: V7 kernel, system calls, drivers, configuration, and headers (`usr/sys/`).
- `userland/` — Original V7 Unix Code: V7 public headers, C library, support libraries, startup code, and system-call stubs.
- `utils/` — Original V7 Unix Code: V7 commands, tools, and games (`usr/src/cmd/` minus `sh/` and `usr/src/games/`).
- `shell/` — Original V7 Unix Code: the V7 Bourne shell (`usr/src/cmd/sh/`).
- `gui/ude/` — ReUnix UDE desktop implementation.
- `include/reunix/` — public ReUnix C interfaces.
- `src/` — host-side ReUnix C tools.
- `tests/` — ReUnix C tests.
- `vendor/` — upstream provenance boundary and checksum manifests.
- `demo/` — boot feasibility demo.
- `assets/` — logo and project assets.
- `docs/` — plans and technical records.

The historical source directories keep original file names and contents verbatim; each carries a `NOTICE.md` marking it as Original V7 Unix Code. ReUnix code carries a project header such as `/* ReUnix project code; not part of original Research Unix V7. */`.

## Validation

Run:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Before every push, review the change with the OpenQodex skill. Check staged diffs for secrets and unrelated changes.

## Agentic development workflow

- Start each task by reading `REUNIX.MD`, this file, and the relevant plan.
- Register ownership with Concord before editing when its client is available; inspect overlaps before claiming files.
- Work in small, testable increments and leave clear progress messages for handoffs.
- Run the CMake and CTest commands above as the minimum validation gate.
- For every push, run `/Users/haseeb-mir/.openqodex/bin/openqodex review` and fix all findings before publishing.
- Never execute untrusted downloads on the host. Inspect archives, checksums, licenses, and build scripts first; use isolated QEMU runs for execution.
- Do not use generated code or another language to replace the required C implementation.
- Do not claim a baseline, driver, or desktop feature works until a reproducible test demonstrates it.
- Keep plans, acquisition records, historical changes, and test evidence in version control.

## Git and collaboration

- `develop` is the primary working and integration branch.
- `master` is the stable public branch.
- Use `feature/*` branches for focused work, for example `feature/<topic>`.
- Keep commits atomic and use descriptive conventional commit messages.
- Before editing, register work with Concord when its client is available; before finishing, publish the outcome and test results.

