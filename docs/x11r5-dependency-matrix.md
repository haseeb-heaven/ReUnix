# ReUnix compatibility matrix for X11R5

Evidence for ReUnix side: `gui/ude/fb.c` (RGB888/RGB565), `platform_v7.c`
(`/dev/fb0`, `/dev/mouse`, `/dev/kbd`), `os/user/v7_libc.c` (no `select`, `socket`,
`mmap`, `sigaction`, `setitimer`, `shmat` found), V7 kernel syscall sources.

| Interface | ReUnix | X11R5 needs | Status |
| --- | --- | --- | --- |
| Framebuffer | `/dev/fb0` blit ioctl, RGB888/565 | DDX writes VGA registers/memory | Adapter/kernel driver required |
| Input | `/dev/mouse`, `/dev/kbd` raw PS/2 | server os input + VGA kbd | Adapter required |
| IPC client/server | V7 pipes only | sockets + SVR4 STREAMS (`/dev/spx`) | Missing prerequisite |
| Event wait | no `select()` | `select()` loop in `server/os/WaitFor.c` | Kernel change required or rewritten loop |
| Timers | V7 alarm/sleep | `setitimer` | Missing |
| Signals | V7 signal | POSIX signal semantics | Adapter |
| Process model | fork/exec/wait | fork/exec | Supported |
| Memory | freestanding malloc/free/realloc | malloc, some mmap/shm | Mostly supported; shm missing |
| Shared libraries | none (static only) | static possible | Supported in principle |
| Fonts | 5x7 bitmap font | BDF/PCF server fonts | Data can be reused |
| Threads | none | core is single-threaded | No pthread requirement in core |

Kernel changes needed for architecture A: sockets/STREAMS or an equivalent transport,
`select()`-like multiplexing, timers, and a user-accessible VGA/linear-framebuffer DDX
path. Userland changes: Xlib/Xt/Xaw/Xol plus libc extensions.
