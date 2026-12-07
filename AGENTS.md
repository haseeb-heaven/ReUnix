# ReUnix agent instructions

## Project identity

ReUnix is a pure-C research project focused on preserving Research Unix V7 while adding a modern IA-32 graphical desktop. The historical foundation is associated with Dennis M. Ritchie and Ken Thompson. Do not imply that they authored ReUnixUI, new drivers, modernization work, or other new components.

## Required constraints

- New code must be C11. Do not add C++, Rust, Python, JavaScript, or another implementation language.
- Preserve historical source and licensing notices verbatim.
- Keep pristine historical inputs separate from downstream changes, preferably under `vendor/`.
- Record every historical behavior change in `HISTORICAL_CHANGES.md`.
- Prefer drivers, adapters, and new files over invasive edits to historical code.
- Target IA-32 first; do not silently change the architecture to x86-64.
- Do not claim a feature is bootable or functional until it has been tested in the documented environment.

## Validation

Run:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Before every push, review the change with the OpenQodex skill. Check staged diffs for secrets and unrelated changes.

## Git and collaboration

- `master` is the stable public branch.
- `develop` is the integration branch.
- Use `feature/*` branches for focused work.
- Keep commits atomic and use descriptive conventional commit messages.
- Before editing, register work with Concord when its client is available; before finishing, publish the outcome and test results.

