# ReUnix Foundation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Establish a public-ready, pure-C ReUnix repository foundation on the Unix V7 lineage with clear historical attribution, governance, build validation, and branch conventions.

**Architecture:** Keep pristine historical inputs under `vendor/`, new C11 code under `kernel/`, `gui/`, and `user/`, and project-wide interfaces under `include/`. The first build is a freestanding-independent C11 bootstrap that validates the repository tooling without claiming to be the V7 kernel.

**Tech Stack:** C11, Clang/GCC, CMake, POSIX host tooling, GitHub CLI, SVG.

## Global Constraints

- ReUnix remains a genuine Unix V7 descendant; it is not a newly written Unix-like kernel.
- New code uses C11 and pure C; no C++ or language runtime dependencies.
- IA-32 is the initial target; QEMU is the first documented runtime target.
- Historical source and notices remain distinguishable from new ReUnix code.
- Dennis M. Ritchie and Ken Thompson receive explicit attribution without implying authorship of UDE.

### Task 1: Repository scaffold

**Files:** Create project directories, CMake files, C11 bootstrap, tests, governance docs, logo, and ignore rules.

- [ ] Add the project layout and initial C11 `reunix-info` executable.
- [ ] Add a CTest smoke test.
- [ ] Add README, license, attribution, contribution, security, conduct, changelog, and historical-change documents.
- [ ] Add `AGENTS.md` with repository-specific rules and branch policy.
- [ ] Add SVG logo and reference it from README.
- [ ] Run `cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure`.
- [ ] Commit the foundation with `chore: bootstrap ReUnix foundation`.

### Task 2: Branches and GitHub publication

- [ ] Create `master`, `develop`, and `feature/reunix-foundation` branches from the foundation commit.
- [ ] Authenticate `gh` as `haseeb-heaven`.
- [ ] Create public repository `haseeb-heaven/ReUnix`.
- [ ] Push all three branches and set `master` as the remote default branch.

