# Microwindows integration status

- Upstream: https://github.com/ghaerr/microwindows
- Pinned revision: `77c9a3559098ab9516b1dd84b3307147e94e0486`
- Local audit copy: `reunix-materials/third_party/microwindows` (materials kit, not shipped)
- Licence: MPL 1.1 (upstream `LICENSE`), with GPL 2.0 as the stated alternative
- Language: C

## Inspected layout

`src/engine` (GDI core), `src/drivers` (screen/input backends), `src/mwin`
(Win32-style widgets), `src/nanox` (client/server, excluded), `src/include`,
`src/fonts`, `src/config`.

## Integration decision

UDE remains the authoritative desktop: window manager, compositor, session,
input routing and framebuffer ownership stay in `gui/ude`. Microwindows is to be
used only through a UDE-owned adapter:

- custom screen driver drawing into the existing `ude_framebuffer`
- input events fed from UDE's existing event queue
- `NANOWM`, Nano-X server/sockets, pthreads, Linux fb/VT/input and X11 disabled

## Not yet done

The adapter, widget API, desktop application integration, tests and QEMU proof
are not implemented. No completion is claimed.
