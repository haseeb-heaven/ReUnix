# X11R5 (SVR4.2) portability audit

Repositories inspected (blobless clone, sparse checkout):
- https://github.com/calmsacibis995/usl-svr42 - X11R5 lives under `common/X11R5/`
- https://github.com/calmsacibis995/svr4-src - top-level `arch cmd head lib pkg proto ucb* uts xcplib`

Verified X11R5 paths (all real in the checked-out tree):
`common/X11R5/server/{ddx,dix,include,os}`, `server/ddx/{io,mfb,mi,sdd,si,snf}`,
`server/ddx/sdd/{vga16,vga256}`, `lib/{X,Xt,Xaw,Xol}`, `clients/twm`,
`uslclients/xterm`, `fonts/{bdf,clients,include}`, `Imakefile`, `Makefile`.

Server architecture:
- DIX (device independent) + DDX (device dependent) + MI (machine independent).
- DDX drivers: `mfb` (monochrome framebuffer), `si` (MI extensions), `sdd/vga16`,
  `sdd/vga256` (direct VGA port I/O, e.g. `inb(0x3C4)/outb(0x3C4,...)` in
  `server/ddx/sdd/vga256/v256.c`), `snf`, `io`.
- OS layer (`server/os`): `WaitFor.c` is a `select()` loop; `connection.c`
  creates listening sockets and uses SVR4 STREAMS (`/dev/spx`) transports.
- Single-threaded event loop; no pthreads in the core server.

Language/porting state: K&R C with implicit declarations. A real compile attempt of
`lib/X/Berklib.c` with `cc -c -Ilib/X -Iserver/include` produced K&R promoted-parameter
warnings and errors for implicit `strchr`/`strrchr`, i.e. even Xlib needs porting work.

Build system: SVR4 Imake (`make World` bootstrap). A plain `make` in
`common/X11R5` exits 2 with "Please use make World, and set BOOTSTRAPCFLAGS if necessary."
and a shell quoting error from the bootstrap recipe.

Conclusion: X11R5 is a complete client/server graphics system, not a drop-in
framebuffer toolkit. Direct integration requires an X server, Xlib, Xt, Xaw/Xol,
an IPC transport, `select()`, signals/timers and a VGA-class DDX, or a new DDX
written against ReUnix.
