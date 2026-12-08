# Proof-of-concept results

Environment: macOS host, SVR4.2 X11R5 source at `common/X11R5` (sparse checkout of the
paths listed in the portability audit).

Attempts and actual results:
1. `timeout 60 make` in `common/X11R5` -> exit 2.
   Output: "Please use make World, and set BOOTSTRAPCFLAGS if necessary." followed by
   `/bin/sh: -c: line 0: unexpected EOF while looking for matching '"'` from the SVR4
   imake bootstrap recipe.
2. `cc -c -Ilib/X -Iserver/include lib/X/Berklib.c -o /tmp/xlib-test.o`
   -> K&R promoted-parameter warnings and errors:
   "call to undeclared library function 'strchr' ... ISO C99 and later do not support
   implicit function declarations".

Not demonstrated (and therefore not claimed): X server initialisation, a working
framebuffer backend, mouse/keyboard delivery, an X11 application, widget interaction.

Why the PoC stops here: the tree requires the SVR4 Imake bootstrap and X11 build
environment, and even Xlib has K&R-era portability errors on a modern compiler. A host
X11R5 build would also need an X server binary for this architecture, which the SVR4 tree
provides only for VGA-class SVR4 hardware.

## Completion percentages
- Source audit: ~70% (paths, server structure, IPC, drivers, licensing evidence
  collected; per-file attribution not exhaustive).
- Prototype: ~10% (two real build/compile attempts, both failing; no running X).
- ReUnix integration: 0% (nothing imported or linked).
