# Pure-C desktop environment evaluation for the AT&T System V track

- **Status:** MATE-first attempt **BLOCKED** (GTK 2 / GLib 2 dependency floor); GTK+ 1.2.10 + Xfce 3.8.18 built and ran in the UnixWare 1.0 (SVR4.2) QEMU guest but is no longer shipped; the shipped System V desktop is **ReUnix Desktop 1.0 Preview** (native C11/Xlib) in release `v0.1.2-sysv-desktop` (`reunix-sysv-desktop-1.0.img` / `.iso`).
- **Date:** 2026-12-25
- **Scope:** Evaluate the pure-C (GTK/glib, no C++/Qt) desktop candidates — MATE, LXDE, Xfce, Enlightenment E16 — against the AT&T System V track base (AT&T SVR4.2-derived UnixWare 1.0 in QEMU with gcc 2.95.3 and X11R5), attempt a real build, and record the newest reachable C-DE generation.
- **Track:** System V (#61/#62, ADR-006). Separate from the V7 track; no kernel, userland or UDE change. No USL/AT&T source or binaries are added to the repository; only scripts, docs, logs and screenshots.

## 1. Result in one paragraph

The only pure-C desktop generation that fits the UnixWare 1.0 base as shipped is the GTK+ 1.2 era:
**glib 1.2.10 + GTK+ 1.2.10 + libXpm 3.5.10 + Xfce 3.8.18** (last Xfce 3.x release, 2002-11) builds
from source inside the guest with gcc 2.95.3 and runs on X11R5 with the Xfwm window manager, the
Xfce panel, Xftree and xterm. MATE (earliest public tag 1.2.0) cannot be built: it requires
GTK+ ≥ 2.18.0 and GLib ≥ 2.19.1 plus GIO, mateconf, cairo and XRandR 1.2, while the GTK 2.6
stack underneath already stops at a missing `iconv` and a libc/​X11R5 without Xft/Xrender/Xrandr
and pthreads. LXDE needs GTK 2 as well. Xfce 4.x also needs GTK 2. E16 (Xlib-only) was not built;
Xfce 3.8.18 is the confirmed ceiling on this base with the current toolchain and X11R5.

## 2. Requirements check

| Requirement | UnixWare 1.0 (SVR4.2) state | Needed by | Verdict |
|---|---|---|---|
| C compiler | gcc 2.95.3 (`/opt/gcc295/bin/gcc`, Stage 3 bootstrap) | GTK 1.2/2.6, Xfce 3.8 | **PASS** — glib/GTK/Xfce compile |
| glib 1.2.10 | no thread implementation needed (`--with-threads=none`) | GTK 1.2, Xfce 3.8 | **PASS** |
| GTK+ 1.2.10 | X11R5 libs; needs `LIBS="-lsocket -lnsl"` for `XOpenDisplay` link | Xfce 3.8 | **PASS** (built static; libtool on this base emits static archives only) |
| Xpm | base `/usr/X/lib/libXpm.so.4.0` is Xpm 3.0c without `XpmReadFileToXpmImage` | Xfce 3.8 configure | **FIXED** — built libXpm 3.5.10 into `/usr/X` |
| `snprintf`/`vsnprintf`, `setenv`/`unsetenv`, `fnmatch`, `strcasecmp`, `mkstemp`, `uname` | missing from SVR4.2 libc; supplied by Stage 3 `libcompat.so` | glib/GTK/Xfce | **PASS** (Stage 3 shims) |
| `setitimer`/`getitimer`, `getdtablesize`, `glob`/`globfree`, `environ` | missing from SVR4.2 libc (link errors in xfwm/xftree) | Xfwm, Xftree | **FIXED** — `stage6-compat6.c` added to `libcompat.so` |
| pthreads | no `pthread.h`, no `libpthread*`/`libthread*`, no pthread symbols | GTK 2 / GLib 2 / MATE | **ABSENT** — not needed by GTK 1.2; GLib 2.6 can be configured `--disable-threads`, later GLib requires threads |
| `libdl`/`dlopen` | absent (Stage 2 finding) | GTK 2 modules | **ABSENT** — not needed for static GTK 1.2 |
| X11R5 vs X11R6 | X11R5 present (Xlib, Xt, Xaw, Xmu, Xol, Shape, XShm); `X11/extensions/` has only `XShm.h` and `shape.h` | GTK 2 / Pango / MATE | **X11R5 only** — no Xft.h, Xrender.h, Xrandr.h; GTK+ 2.6.10 configure expects X11R6-era APIs and Xft/Pango |
| `iconv` | undefined at link; no libiconv | GLib 2.x | **ABSENT** — glib 2.6.6 configure stops here |
| `pkg-config` | absent | GLib 2.x / libXpm 3.5 configure | **ABSENT** — a stub only gets glib 2.6.6 configure to the iconv check |
| C99 / modern libc | gcc 2.95.3 is C89 with GCC extensions | MATE 1.2 / GLib 2.19 / GTK 2.18 | **NOT AVAILABLE** — no toolchain upgrade on this base |

## 3. MATE-first attempt (blocked)

Per the owner instruction the MATE route was tested first. There is no MATE 1.0 release tag in the
upstream repository; the earliest tag is **mate-desktop-1.2.0**.

- `mate-desktop-1.2.0/configure.ac`: `GTK_REQUIRED=2.18.0`, `GLIB_REQUIRED=2.19.1`, and
  `PKG_CHECK_MODULES` for `gdk-pixbuf-2.0`, `gio-2.0`, `mateconf-2.0`, startup-notification and
  RandR.
- `mate-panel-1.2.0/configure.ac`: `GLIB_REQUIRED=2.25.12`, `GTK_REQUIRED=2.19.7`, plus cairo,
  libwnck, dbus-glib, librsvg and `xrandr >= 1.2.0`.
- The GTK 2 floor underneath (*gtk+-2.6.10*, the oldest GTK 2 tried): `glib-2.0 >= 2.6.0`,
  `atk >= 1.0.1`, `pango >= 1.8.0`, X11R6 checks (`XConvertCase`, `XInternAtoms`) and Xrandr/Xrender
  probes.
- **glib 2.6.6 configure (real attempt in the guest):** first failure `pkg-config not found`;
  with a minimal pkg-config stub it failed at
  `configure: error: *** No iconv() implementation found in C library or libiconv`.
- The guest also has no `Xft.h`, `Xrandr.h` or `Xrender.h`, so pango/GTK 2/MATE cannot be
  completed on X11R5 even if libiconv were added.

Verdict: **MATE cannot build on UnixWare 1.0 with gcc 2.95.3 and X11R5 as-is.** Exact logs and
source requirement lines: [mate-first-blockers.txt](evidence/sysv-cde-eval/mate-first-blockers.txt),
[requirements-unixware10.txt](evidence/sysv-cde-eval/requirements-unixware10.txt).

## 4. Fallback: GTK 1.2 + Xfce 3.8.18 (built and running)

Build sequence in the guest (all steps executed, logs kept):

1. **glib 1.2.10** — `./configure --prefix=/usr/local --with-threads=none --disable-static`;
   `gmake`; `gmake install`.
2. **gtk+ 1.2.10** — configure with `LIBS="-lsocket -lnsl"`,
   `--with-x --x-includes=/usr/X/include --x-libraries=/usr/X/lib --disable-static`; `gmake`;
   `gmake install`. Installed `libgtk.a` (15,056,002 bytes) and `libgdk.a` (3,323,448 bytes).
3. **libXpm 3.5.10** — Xfce 3.8's configure rejected the base Xpm 3.0c
   (`XpmReadFileToXpmImage` missing); built and installed libXpm 3.5.10 into `/usr/X`, and pointed
   `libXpm.so` at the resulting static archive (SVR4.2 libtool produces static archives only).
4. **libc gap shims** — `stage6-compat6.c` (`setitimer`, `getitimer`, `getdtablesize`, `glob`,
   `globfree`, `environ`) linked into `/usr/lib/libcompat.so` alongside the Stage 3 compat module.
5. **Xfce 3.8.18** — configure with X11 paths, `gmake`, install `xfwm`, `xfce`, `xftree`,
   `xfpager` and the Xfce data directories under `/usr/local/share/xfce`.
6. **Session** — stop the stock xdm/X; start `/usr/X/bin/X :0`, `xfwm`, `xfce` panel, plus
   `xsetroot`, `xterm` and `xftree` for the demo window set.

Runtime evidence (guest `uname -a`: `UNIX_SV uxw 4.2 1 i386 386/AT`):

- `xfwm -version`: `Xfwm Version 3.8.18`, built with Xft/Xinerama/XSM/Imlib/gdk-pixbuf disabled.
- `glib-config --version` = `1.2.10`, `gtk-config --version` = `1.2.10`.
- Running processes: `/usr/local/bin/xfwm`, `/usr/local/bin/xfce`, `xterm`,
  `/usr/local/bin/xftree`.
- Screenshots: [Xfce desktop with Xftree, xterm and panel](evidence/sysv-cde-eval/unixware10-xfce38-gtk12-desktop.png),
  [Xfce panel alone](evidence/sysv-cde-eval/unixware10-xfce38-panel.png).

### Attempt log / fixes required

| Step | Issue observed | Resolution |
|---|---|---|
| glib 1.2 configure | libtool 1.3.4 `exec "${ORIGINAL_CONFIG_SHELL}"` with empty variable (echo test fails on UnixWare) | patch `ltconfig` to fall back to `/bin/sh` |
| `make` | `/usr/bin/make` absent | use `/opt/bin/gmake` (GNU make 3.70) |
| GTK 1.2 configure | `libX11 not found` because SVR4 X11 needs TLI/socket libs | `LIBS="-lsocket -lnsl"` |
| GTK 1.2 link | `ar: No space left on device` at libgtk.a | raise `ulimit -f 100000` (UnixWare default 8192 KB) |
| Xfce configure | `libXpm not found` — Xpm 3.0c lacks `XpmReadFileToXpmImage` | build libXpm 3.5.10 |
| Xfwm link | `setitimer`, `getdtablesize` undefined | add shims to `libcompat.so` |
| Xftree link | `glob`/`globfree`, `environ` undefined | add shims/shared symbol to `libcompat.so` |
| install | disk full on 453 MB root (static binaries ~4-19 MB each) | free Corel/emacs and build trees, install only xfwm/xfce/xftree/xfpager + data |
| xfce `-version` probe | `xfce` launches the panel; `-version` is not a CLI option | use `xfwm -version`; verified by process list/screenshot |

## 5. Newest C-DE generation reachable

- **Confirmed reachable:** GTK+ 1.2.10 + **Xfce 3.8.18** (pure C) on UnixWare 1.0/X11R5 with gcc 2.95.3.
- **Not reachable on this base:** MATE 1.2+ and LXDE (both require GTK 2 with GLib 2.19+/GIO/cairo/Xft/Xrandr and a newer toolchain); Xfce 4.x (GTK 2).
- **Untested alternative:** Enlightenment E16 (Xlib-only C, no GTK) could in principle run on X11R5 and might be newer than Xfce 3.8, but it is a window manager/desktop shell of the same era and was not built here. Xfce 3.8.18 is the ceiling demonstrated by this evaluation.

Reproduce with `tools/sysv/stage6-fetch.sh`, `tools/sysv/stage6-guest-cde.sh` (inside the guest) and
`tools/sysv/run-cde-session.sh` (host); source checksums are in `tools/sysv/stage6-fetch.sh` and the
Stage 6 section of `tools/sysv/README.md`.

## 6. Evidence paths

- `docs/evidence/sysv-cde-eval/unixware10-xfce38-gtk12-desktop.png` — Xfce 3.8.18 desktop (Xftree, xterm, panel, Xfwm).
- `docs/evidence/sysv-cde-eval/unixware10-xfce38-panel.png` — Xfce panel on X11R5.
- `docs/evidence/sysv-cde-eval/requirements-unixware10.txt` — guest compiler/threads/iconv/X11R5 probe output.
- `docs/evidence/sysv-cde-eval/mate-first-blockers.txt` — MATE 1.2 requirements, glib 2.6.6 configure log tail, verdict.
- `docs/evidence/sysv-cde-eval/xfce-build-versions.txt` — xfwm 3.8.18 version/build options and build log tails.
- Scripts: `tools/sysv/stage6-fetch.sh`, `tools/sysv/stage6-guest-cde.sh`, `tools/sysv/stage6-compat6.c`, `tools/sysv/stage6-cde-session.sh`, `tools/sysv/run-cde-session.sh`.

## 7. Stage 8 — boot into Xfce 3.8 without the UnixWare login (2026-12-25)

The cde image (`~/.capy/work/sysv/cde/uxdir/unixware10.qcow2`) now runs Xfce 3.8.18 at boot. The stock `xdm` entry `/etc/rc2.d/S69xdm` is disabled and `/etc/rc2.d/S99reunix-desktop` runs `/usr/local/sbin/reunix-desktop` (installed from `tools/sysv/stage8-xfce-session.sh`) via init/rc2. The session starts X :0, `xfwm`, the `xfce` panel, `xftree` and `xterm`; `LD_LIBRARY_PATH=/usr/X/lib:/usr/local/lib:/usr/lib` is required so the GTK 1.2 panel finds `libXext.so.1`. Verified after a fresh reboot: no `xdm`, X :0 and all four Xfce processes running, desktop rendered with no login dialog. Evidence: [unixware10-xfce38-stage8-autostart.png](evidence/sysv-cde-eval/unixware10-xfce38-stage8-autostart.png). Reproduce with `tools/sysv/stage8-autostart.sh xfce`.

## 8. Stage 9 — owner verdict: replace the 2002 stack with a 2026 desktop (2026-12-25)

The owner ruled that Xfce 3.8 + GTK 1.2 is too old to ship as a modern desktop in 2026. The evaluation
was re-run with fresh evidence from the running guest to find exactly where the ceiling is and then to
deliver the newest desktop that really builds and runs on the AT&T SVR4.2 base.

### Verified ceiling of the base

| Layer | Evidence from the running guest | Consequence |
|---|---|---|
| X server | `xprobe`: `USL's XWIN WGS with VGA256 display. [(using vt01)] release=4 protocol=11.0`; 1280x1024, depth 8, **one PseudoColor visual**; only extensions `SHAPE` and `XIdle` | **No XRender, Xft, Xfixes, Composite, RandR, MIT-SHM, XTEST, BIG-REQUESTS.** There is no X11R6/R6.4/R7 server for SVR4.2; a modern X.Org server would require replacing libc/DRM/input layers (same wall as the KDE ceiling). |
| Fonts | Only `.snf` bitmap fonts and the USL Type 1 fonts (`/usr/X/lib/fonts/type1/*.pfa`, Adobe Helvetica/Courier/Times clones); server Type 1 rendering is not enabled (`-renderer pfa`, font paths and `-fp` all load only 8 Helvetica bitmaps) | Anti-aliased text cannot come from X; **FreeType 2.1.10** was built in-guest (gcc 2.95.3) and loads the original Type 1 `.pfa` faces directly. |
| Compiler/libc | gcc 2.95.3 is C89 with GCC extensions; no pthreads, no iconv, no per-user libraries; 64 MiB kernel memory ceiling; 453 MiB root filesystem | GLib 2.x/GTK 2/3, Xfce 4.x, MATE and LXDE remain unreachable (unchanged from §2–§5). |
| 8-bit display | 256-cell PseudoColor default colormap | The new toolkit draws in RGB and dithers through a tailored 212-colour palette (48-step gray ramp + 5×5×5 cube + 39 modern accent colours) to an 8-bit `XImage`. |

**Xfce ceiling:** Xfce 3.8.18 + GTK+ 1.2.10 is still the newest real Xfce/GTK generation buildable on
this base. Xfce 4.20 / GTK 3.24 / GLib 2.80 and Xfce 4.12 / GTK 2.24 are blocked by the combination of
no XRender/Xft server, no pthreads/iconv, gcc 2.95.3 (no C99) and the 64 MiB kernel memory ceiling.

### Delivered alternative: ReUnix Desktop 1.0 (native C11/Xlib, 2026)

Because the Xfce/GTK route is hard-blocked, Stage 9 delivers **ReUnix Desktop 1.0**, a modern desktop
written in C (C89-compatible subset of C11 so it compiles with the guest's gcc 2.95.3; no C++, no
third-party toolkit):

- **8-bit Xlib canvas**: RGB raster canvas with anti-aliased SDF vector shapes, rounded corners,
  layered gradients, shadows, 32-bit-style procedural icons and ordered dithering to the 8-bit
  PseudoColor display (212-colour palette). The SHAPE extension gives shaped rounded windows/dock/menu.
- **FreeType 2.1.10 text** (minimal Type 1 build, in-guest, 350,026-byte static library): anti-aliased
  text drawn from the original USL Type 1 fonts (`HV______.pfa`, `HVB_____.pfa`, `COM_____.pfa`,
  `COB_____.pfa`) with per-glyph caching.
- **Window manager**: reparenting WM (title bar, drag, maximize, minimize, close, task list), ICCCM
  `WM_DELETE_WINDOW`, focus handling, xterm/vi/ed external clients, resize grip.
- **Desktop shell**: gradient wallpaper, desktop icons, top panel with logo + Applications menu +
  live task buttons + clock/date, bottom dock, application launcher menu labelled MODERN / LEGACY /
  ORIGINAL.
- **Built-in apps**: modern Files browser (real `opendir`/`stat`, folder navigation, double-click),
  modern Text Editor (FreeType Courier, cursor, typing, Ctrl+S save to `/work/reunix/notes.txt`),
  System Info card, plus launchers for xterm, original AT&T `vi` and `ed`.
- **Boot**: S69xdm stays disabled; S99reunix-desktop runs `/usr/local/sbin/reunix-desktop` from
  `tools/sysv/stage9-modern-session.sh`, which starts X :0 and `reunix-desktop` (default
  `REUNIX_DESKTOP_OPEN=files,info`).

Evidence: `docs/evidence/sysv-modern/xprobe.txt`, `limits-and-session.txt`,
`docs/evidence/sysv-modern/reunix-desktop-1.0-boot.png`, showcase
`docs/screenshots/sysv-reunix-desktop-1.0.png`. Build/install scripts: `tools/sysv/stage9-fetch.sh`,
`tools/sysv/stage9-guest-build.sh`, `tools/sysv/stage9-modern-session.sh`; C sources under
`tools/sysv/modern-desktop/`.

**Honest statement:** the image ships ReUnix Desktop 1.0 (a new 2026 C11 desktop), not Xfce 4.20 or
GTK 3.24; those are impossible on the AT&T SVR4.2 + X11R5 base. Xfce 3.8 is no longer started by the
image and its static GTK binaries were removed to make room for the new stack.

**Release:** the shipped desktop image is published as
[`v0.1.2-sysv-desktop`](https://github.com/haseeb-heaven/ReUnix/releases/tag/v0.1.2-sysv-desktop)
with assets `reunix-sysv-desktop-1.0.img`, `reunix-sysv-desktop-1.0.iso` and `SHA256SUMS`; it
supersedes the deleted `v0.1.0-xfce38` prerelease.
