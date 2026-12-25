# ReUnix KDE Desktop Plan

- **Status:** Accepted — owner decision (ADR-005): **Path A, "KDE-styled UDE now"**. Real KDE/System V (Path B) is not pursued; no Qt/C++, KDE or X11 code enters the tree.
- **Full analysis:** [KDE_FEASIBILITY.md](KDE_FEASIBILITY.md).
- **Implemented in:** `gui/ude/` on `feat/kde-style-ude` (Breeze default theme, Kickoff launcher, KRunner search, task manager, tray, docs/screenshots evidence).

## Summary

No KDE generation can run on the Research Unix V7 / IA-32 kernel as it stands: V7 lacks the memory model, POSIX runtime, C++ toolchain, shared-library ecosystem, X11/Wayland server, DRM/KMS, D-Bus, udev and session service that even KDE 1 requires. The realistic delivery on the current track is a **KDE-style UDE desktop** in native C11, which keeps the OS core AT&T Unix code and preserves the C11-only rule. A **genuine KDE** userland requires the separate AT&T System V track: SVR4.2 (`usl-svr42`) is the only complete AT&T i386 tree with X11R5/Open Look, making a historical KDE 1.x/Qt 1.4 port the only plausible genuine-KDE route; modern Plasma 6 would require reimplementing a Linux-compatible OS and is not realistic.

## Recommended path (Path A): KDE-style native C11 UDE on V7

| Area | Change | Acceptance |
|---|---|---|
| Baseline | Land UDE restoration (PR #67) | `gui/ude` present on `integration/v7-baseline`; host CTest green |
| Theme | Breeze/Breeze Dark default profile with Midnight/Paper fallback | Host test asserts default palette and profile switching; QEMU screenshot |
| Shell | KDE-style panel, launcher, settings centre, search (KRunner-like), file manager (Dolphin-style), terminal, lock screen | Host tests for search/action dispatch, navigation, persistence, lock input blocking; QEMU 1280x720 evidence |
| Documentation | Label desktop as "KDE-style UDE", never "KDE" | Docs and UI About page state the distinction |

The OS core remains Research Unix V7/AT&T Unix; all new code is C11; no third-party desktop stack links into the kernel or base image.

## Optional path (Path B): genuine KDE on AT&T System V — requires owner decision

- **Base:** SVR4.2 (`calmsacibis995/usl-svr42`, USL i386) on a separate branch per ADR-003. V7 kernel stays untouched.
- **Scope:** Historical KDE 1.1.x + Qt 1.4x on SVR4.2 X11R5 (VGA16/VGA256 DDX, Xlib/Xt/Xaw/Xol, `olwm`), requiring a C++ toolchain port, X11R6 gap resolution, and a C++ userland exception.
- **Licensing gate:** SVR4.2 files carry USL/AT&T proprietary notices and no repository license; no source enters ReUnix until component-level rights are verified. illumos (CDDL) is reference-only and not AT&T code; Oracle Solaris 11.4 is not open source.
- **Cost:** 12–36 person-months for a minimal KDE 1 session; KDE 2/3 adds years. Modern Plasma 5/6 is not a realistic path.

### Milestone ladder (if approved)

1. **M0 — SVR4.2 boot:** historical i386 image boots in QEMU with raw log (`uname`, login prompt).
2. **M1 — X11R5 server:** SVR4.2 X11R5 server starts in QEMU; simple X client renders.
3. **M2 — C++ toolchain:** target C++ compiler builds and runs a smoke program on SVR4.2.
4. **M3 — Qt 1.4:** Qt 1.4 library and a widget app build against the SVR4 X11/Wayland-free stack.
5. **M4 — KDE 1 core:** kdesupport/kdelibs build; X11R6 compatibility resolved.
6. **M5 — KDE session:** kdesktop/kpanel/kwin session starts and is usable in QEMU.
7. **M6 — Apps and OS integration:** KDE 1 applications, login/session flow, documented evidence.

## First steps for Path A (when PR #67 lands)

1. Make Breeze the default UDE profile and verify theme/profile switching in a host test + QEMU screenshot.
2. Implement KRunner-style global search with deterministic host tests (query, ranking, action launch, no-result).
3. Finish Dolphin/System Settings-style workflows and lock/unlock input blocking with persistence tests, tracking issues #4 and #25.

All acceptance evidence must record exact commands, exit codes, and raw output; QEMU claims require the materials kit described in `docs/MASTER_REPOSITORY_AUDIT.md` §4.4.
