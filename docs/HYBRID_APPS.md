# ReUnix applications — provenance and hybrid wrappers

**Track:** AT&T System V + real KDE 1.1.2 (UnixWare 1.0 / SVR4.2-derived in QEMU)  
**Status:** Hybrid wrappers are now pure C11 (Xlib), provenance labels and the
acceptance test are verified inside the guest (2026-12-25).  
**Issue:** #82 (tracking). **Branch:** `feat/hybrid-c-wrappers` (off `develop`).  
**Non-goals:** no rewrite of any AT&T Unix tool; no V7 UDE change; no non-AT&T Unix base.

## 1. Model

ReUnix keeps the original AT&T Unix applications first-class and puts a modern
KDE 1.1.2 / Qt 1.44 desktop on top. Every launcher entry, menu item and application
window states its provenance:

| Label | Meaning | Examples |
|---|---|---|
| **ORIGINAL** | An AT&T UNIX System V application supplied by the UnixWare 1.0 guest. | `/usr/bin/ed`, `/usr/bin/vi`, `/bin/sh`, `/usr/bin/sed`, `/usr/bin/awk`, `/usr/sbin/tar`, `/usr/bin/cpio`, `/usr/bin/compress` |
| **MODERN** | A KDE 1.1.2 / Qt 1.44 desktop component (upstream third-party C++). | `kwm`, `kpanel`, `krootwm`, `kstart`, `kvt` |
| **HYBRID** | A thin **C11 / Xlib** ReUnix front-end that launches and drives a real original AT&T System V tool. | ReUnix Editor → `/usr/bin/ed`; ReUnix Terminal → `kvt` + `/bin/sh`; ReUnix Files → `/usr/bin/ls`, `cp`, `mv`, `tar`, `compress` |

A HYBRID app never re-implements the Unix tool: the tool is the engine, and the
ReUnix C11 window only supplies the interface.

### C-only rule for ReUnix code

- `reunix-ed`, `reunix-fm` and `reunix-apps` are **C11 source** (`*.c`) built
  inside the guest with gcc 2.95.3 against plain X11R5 Xlib. They use no Qt,
  no C++ and no KDE API. The previous C++ wrappers were deleted.
- Upstream KDE 1.1.2 and Qt 1.44 (including `kvt`) remain **third-party C++**
  userland built as-is; they are not ReUnix code and are never mixed into the
  C wrappers.
- ReUnix installs its files under `/work/reunix/` (not `/work/hybrid/`).

## 2. Original AT&T Unix application inventory (UnixWare 1.0 guest)

`uname -a` → `UNIX_SV uxw 4.2 1 i386 386/AT`. Commands were probed with
`what(1)`, `ls -l` and live runs in `/tmp/invtest`. Exact raw output is in
[hybrid-app-inventory.txt](evidence/sysv-kde-eval/hybrid-app-inventory.txt).

| Original application | Path (hardlink/symlink) | Build/version string (`what`) | Probe |
|---|---|---|---|
| **ed** | `/usr/bin/ed`, `/bin/ed` | `/usr/bin/ed.sl 1.1 1.0 10/31/92 3162 Univel` | **RUNS** — `ed` replaced lines and wrote a file |
| **vi / ex** | `/usr/bin/vi`, `/usr/bin/ex`, `/bin/vi` | `/usr/bin/vi.sl 1.1 1.0 10/31/92 11909 Univel` (shared binary) | **RUNS** — `ex -s -c ...` returned 0 |
| **sed** | `/usr/bin/sed` | `sed.sl 1.1 1.0 10/31/92 44189 Univel` | **RUNS** — `sed 's/world/unix/'` |
| **awk** | `/usr/bin/awk` | `oawk.sl 1.1 1.0 10/31/92 3748 Univel` | **RUNS** — `awk '{print $1+$2}'` → `7` |
| **sh** | `/bin/sh`, `/usr/bin/sh` | `/sbin/sh.sl 1.1 1.0 10/31/92 318 Univel` | **RUNS** — `sh -c 'echo sh_ok'` |
| **tar** | `/usr/sbin/tar` (`/usr/bin/tar` symlink) | `tar.sl 1.1 1.0 10/31/92 16890 Univel` | **RUNS** — created and listed `t.tar` |
| **cpio** | `/usr/bin/cpio` | `cpio.sl 1.1 1.0 10/31/92 49675 Univel` | **RUNS** — created `c.cpio` |
| **compress / uncompress** | `/usr/bin/compress`, `/usr/bin/uncompress` | `compress.sl 1.1 1.0 10/31/92 19059 Univel` | **RUNS** — `compress -f` / `uncompress -c` round trip |
| **uucp** | `/usr/bin/uucp` (setuid `uucp`) | `uucp.sl 1.1 1.0 10/31/92 31627 Univel` | present; UUCP transport not exercised |
| **ls, cp, mv, mkdir, rm** | `/usr/bin/*` | System V UnixWare 1.0 binaries | **RUN** — used by ReUnix Files; `ls` verified in UI |
| **pack, unpack, gzip, zcat, dc** | `/usr/bin/*` | present in `/usr/bin` | present (not part of the hybrid app set) |
| **pack grade/archiver family** | `/usr/bin/pack`, `/usr/bin/unpack`, `/usr/bin/tar`, `/usr/bin/cpio`, `/usr/bin/compress` | present | present |

## 3. Hybrid applications

Sources: `tools/sysv/hybrid/` (all wrappers are C11 `.c` sources).

| App | Type | Modern layer | Original tool driven | Window caption / About |
|---|---|---|---|---|
| `reunix-ed` | HYBRID | ReUnix C11 / Xlib window over the KDE 1.1.2 desktop | `/usr/bin/ed` via a pipe; Open runs `1,$p`; Save sends `1,$c` / `a` then `w` and `q` to the real `ed`, then verifies the file on disk | `[HYBRID] ReUnix Editor - Xlib C front-end + AT&T System V /usr/bin/ed`; About/Help names both layers |
| `kvt` (`reunix-term.sh`) | HYBRID | KDE 1.1.2 `kvt` terminal (upstream Qt 1.44) | `/bin/sh` (original System V shell) | `[HYBRID] ReUnix Terminal - kvt + AT&T System V /bin/sh`; Help→About names both layers |
| `reunix-fm` | HYBRID | ReUnix C11 / Xlib window over the KDE 1.1.2 desktop | `/usr/bin/ls`, `/usr/bin/cp`, `/usr/bin/mv`, `/usr/bin/mkdir`, `/usr/bin/rm`, `/usr/sbin/tar`, `/usr/bin/compress`, `/usr/bin/uncompress` (each button executes the real tool with `execv` and shows its stdout/exit code) | `[HYBRID] ReUnix Files - Xlib C front-end + AT&T System V ls/cp/mv/tar/compress`; About/Help names both layers |
| `reunix-apps` | launcher | ReUnix C11 / Xlib launcher | lists and launches ORIGINAL / MODERN / HYBRID entries; spawns `reunix-ed`, `reunix-fm`, `kvt` and the original tools | `ReUnix Applications - ORIGINAL / MODERN / HYBRID provenance launcher`; About/Help explains the model |

### Provenance labelling in the desktop

- **Window titles** carry `[HYBRID]` / `[ORIGINAL]` / `[MODERN]` and the names of both layers.
- **About/Help** in the editor and files apps shows the provenance text with the
  original tool path/version and the C11 / Xlib layer. The `kvt` Help→About text
  was patched in the guest to add the same provenance lines for the terminal.
- **kpanel / krootwm menus**: `tools/sysv/hybrid/desktop/*.kdelnk` are installed
  under `/work/kde/share/applnk/ReUnix/`; the top-level `.directory` SortOrder is
  extended with `ReUnix`. Entries: `ORIGINAL - ed`, `ORIGINAL - vi`,
  `ORIGINAL - sh`, `HYBRID - ReUnix Editor`, `HYBRID - ReUnix Terminal`,
  `HYBRID - ReUnix Files`, `ReUnix App Launcher`.
- **Standalone launcher**: `reunix-apps` shows all three groups with labels and
  an About / Help provenance legend.

## 4. Build instructions (guest)

Prerequisite: the Stage 3 guest image (`docs/SYSV_KDE_TRACK.md`) with
`/opt/gcc295/bin/gcc` and `g++` 2.95.3, X11R5 Xlib headers in `/usr/X/include`,
KDE 1.1.2 libs in `/work/kde`, and the KDE sources in
`/work/src/kdebase-1.1.2`.

```sh
# 1. Copy sources from the repository into the guest (telnet/tftp or a shared dir):
#    tools/sysv/hybrid/*              -> /work/reunix/src/
#    tools/sysv/hybrid-guest-build.sh -> /work/reunix/build.sh
# 2. Inside the UnixWare 1.0 guest:
sh /work/reunix/build.sh
```

`tools/sysv/hybrid-guest-build.sh` does the following inside the guest:

- Builds `reunix-ed`, `reunix-fm`, `reunix-apps` as **C11 with gcc 2.95.3**
  against plain Xlib:
  `gcc -O2 -D_UNIXWARE -I/work/reunix/src -I/usr/X/include ... -L/usr/X/lib -lX11 -lsocket -lnsl -lcompat`.
- Patches and builds upstream KDE 1.1.2 `kvt` from
  `/work/src/kdebase-1.1.2/kvt` with g++ (adds the `seteuid` prototype for
  g++ 2.95.3 and the ReUnix HYBRID provenance text in Help→About) and installs
  it as `/work/reunix/bin/kvt`. This is the only C++ component, and it is
  third-party KDE code.
- Installs the launcher scripts into `/work/reunix/bin/` and the `.kdelnk`
  menu entries into `/work/kde/share/applnk/ReUnix/`.

The KDE 1.1.2 `kvt` binary needs `-vt_bg black -vt_fg white` under the
UnixWare X server (otherwise the terminal draws white-on-white); the launcher
scripts already pass those colours.

## 5. Acceptance test

Script: `tools/sysv/hybrid-acceptance.sh` (host-side; talks to the QEMU guest
over the telnet console and the QEMU monitor). It can boot the guest if
the telnet port is closed, or use a running guest.

```sh
# from the repository root (QEMU guest on ports 25223/4447):
tools/sysv/hybrid-acceptance.sh
```

Observed output (`docs/evidence/sysv-kde-eval/hybrid-acceptance.txt`):

```
KDE_ALREADY_RUNNING
BEFORE_FILE:
original AT&T System V note line one
second original line
ED_TOOL:
-r-xr-xr-x   2 bin      bin        34464 Nov  2  1992 /usr/bin/ed
LAUNCHED_HYBRID_EDITOR
AFTER_FILE:
original AT&T System V note line one
second original line
HYBRID_ACCEPTANCE: edited through original /usr/bin/ed
AFTER_SIZE:
-rw-r--r--   1 root     sys          113 Dec 25 13:38 /work/reunix/acceptance.txt
VERIFY_MARKER=PRESENT
VERIFY_ORIGINAL_LINE=RETAINED
HYBRID_ACCEPTANCE_RESULT=PASS
```

What the test does:

1. Starts the KDE 1.1.2 desktop (`X :0`, `kwm`, `kpanel`, `krootwm`) if needed.
2. Writes `/work/reunix/acceptance.txt` with two original System V lines.
3. Launches the HYBRID `reunix-ed` C11/Xlib window with
   `--auto-edit "HYBRID_ACCEPTANCE: edited through original /usr/bin/ed"`.
   The app executes `/usr/bin/ed` with `1,$c ... . w q`; the screenshot
   ([hybrid-acceptance-editor.png](evidence/sysv-kde-eval/hybrid-acceptance-editor.png))
   shows the `[HYBRID]` C11/Xlib window, the ed transcript and the verified status.
4. Re-reads the file on disk from the guest and verifies the marker is present
   and the original line is retained. Result: **PASS**.

The same edit can be exercised interactively: open `reunix-ed` from the KDE
menu, edit the text, press **Save (ed)** or Ctrl+S; the status bar reports
`Saved via /usr/bin/ed; file content verified on disk`.

## 6. Evidence

All under `docs/evidence/sysv-kde-eval/`:

| File | Content |
|---|---|
| `hybrid-app-inventory.txt` | Raw `what`/`ls`/runtime probes of the original System V apps |
| `hybrid-acceptance.txt` | Raw scripted acceptance run output (C11 editor) |
| `hybrid-acceptance-editor.png` | HYBRID C11/Xlib editor window after `ed` save (title, transcript, verified status) |
| `hybrid-launcher.png` | C11/Xlib standalone provenance launcher (ORIGINAL / MODERN / HYBRID) |
| `hybrid-files.png` | C11/Xlib HYBRID file utility showing real `/usr/bin/ls -la` output |
| `hybrid-terminal.png` | HYBRID kvt terminal running `/bin/sh` with `uname -a` |
| `hybrid-terminal-prompt.png` | HYBRID terminal with `[HYBRID]` title and System V shell prompt |

## 7. Files

- `tools/sysv/hybrid/reunix-prov.h` — shared C provenance strings, process/pipe helpers.
- `tools/sysv/hybrid/reunix-xui.h` — minimal C11 / Xlib widget helpers (fields, buttons, log view).
- `tools/sysv/hybrid/reunix-ed.c` — HYBRID C11 editor driving `/usr/bin/ed`.
- `tools/sysv/hybrid/reunix-fm.c` — HYBRID C11 file utility driving the original tools.
- `tools/sysv/hybrid/reunix-apps.c` — C11 provenance launcher.
- `tools/sysv/hybrid/launchers/*.sh` — ORIGINAL / HYBRID launch wrappers.
- `tools/sysv/hybrid/desktop/*.kdelnk` — kpanel/krootwm menu entries.
- `tools/sysv/hybrid-guest-build.sh` — guest C build/install script.
- `tools/sysv/hybrid-acceptance.sh` — scripted acceptance test.

No USL/AT&T binary or media is stored in the repository; the scratch guest
image and kvt/Qt sources live under `~/.capy/work/sysv/hybrid/`.
The former C++ wrappers `reunix-ed.cpp`, `reunix-fm.cpp` and
`reunix-apps.cpp` were removed (no C++ remains under `tools/sysv/hybrid/`).

## 8. Notes and limits

- The ReUnix wrappers are pure C11 and link only Xlib. Upstream KDE 1.1.2 /
  Qt 1.44 (`kvt` and the desktop components) is third-party C++ userland built
  with the historical g++ toolchain; it is not ReUnix code.
- The original tool binaries are supplied by the UnixWare 1.0 guest and remain
  untouched.
- `ed` applies full-file replacement (`1,$c`) on Save; a real line-based editor
  command stream is sent over a pipe, and ed's stdout/exit code is shown in the
  transcript pane.
- kvt is the KDE 1.1.2 terminal; its obsolete Qt 1.44 code required the
  `seteuid` prototype fix and the HYBRID About patch documented above.
- The `reunix-apps` MODERN entries describe the running KDE components; they do
  not spawn duplicate window managers.
