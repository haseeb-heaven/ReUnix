# ReUnix X11 graphics foundation (V7 / IA-32, W2)

Date: 2026-12-26. Branch: `feature/x11-graphics-foundation`. Base: AT&T Research Unix V7
(`os/kernel/`, `os/user/`), IA-32 only, C11 only. Nothing in this stack changes a historical
V7 source file; historical `kernel/`, `userland/`, `utils/`, `shell/` and `vendor/` remain
verbatim.

## What is implemented

| Component | Files | Notes |
| --- | --- | --- |
| Framebuffer multi-mode | `include/reunix/v7_devices.h`, `os/kernel/reunix/dev_fb.c` | `/dev/fb0` keeps `GET_INFO`/`BLIT_RECT`/`WAIT_TICK` and adds `REUNIX_FB_IOCTL_SET_MODE 0x5209` and `REUNIX_FB_IOCTL_GET_MODES 0x520a` (`struct reunix_fb_mode`, `struct reunix_fb_mode_list`). Modes: 640×480, 800×600, 1024×768, 1280×720, all 32 bpp; default 1280×720; width/height/pitch/size follow the mode, blits are bounds-checked. |
| X11 wire-protocol server | `os/user/cmd_xorg.c` (entry), `os/user/x11_server.c`, `x11_wm.c`, `x11_draw.c`, `x11_internal.h`, `x11_wire.h`, `x11_font.h` | Built as `/usr/bin/Xorg`. Speaks the X11 core protocol over AF_UNIX `/usr/reunix-x11.sock` (the Linux abstract-socket name is not available; the path is the well-known ReUnix display socket): connection setup with auth fields, `InternAtom`/`GetAtomName`, windows/GCs/pixmaps, properties, events, cut buffers, selections, `WM_PROTOCOLS`/`WM_DELETE_WINDOW`. Extensions: SHAPE 1.1 (rectangles, query extents, input clipping), RANDR 1.2 subset (mode list, get/set screen size), RENDER 0.11 subset (pictures, solid fills, composite). |
| libX11 | `os/user/libx11_trueunix.c`, sysroot headers `X11/{X.h,Xlib.h,Xutil.h,extensions/{shape.h,Xrandr.h,Xrender.h}}` | Rebuilt on the wire protocol instead of an in-process shim. Links into the True Unix sysroot (`x11` pkg-config). XID ranges: base `0x10000000`, mask `0x1fffff`; root `0x81`, default visual `0x21`, default colormap `0x20`. |
| Window manager | `os/user/x11_wm.c`, `x11_draw.c` | Built into the server: managed frames (title bar, accent border, min/max/close buttons), focus, stacking, 4 workspaces (Ctrl+Alt+Right/Left), title-bar drag move, corner resize, close button delivering `WM_DELETE_WINDOW`, taskbar + workspace switcher + clock panel, override-redirect windows. |
| Input | `os/user/x11_wm.c` (`x11_input_poll`, `handle_key`, mouse handlers) | Reads `/dev/kbd` (scancode→keycode = scancode+8, keysym table) and `/dev/mouse` (relative deltas, buttons). Server polls input every loop tick alongside client sockets. |
| Supervisor / recovery | `os/user/cmd_xwatch.c` | Forks/execs `/usr/bin/Xorg`, writes `/usr/reunix-xorg.pid`, restarts it when it exits and logs attempts (`REUNIX_XWATCH_START attempt=N`). On restart the server reopens `/dev/fb0`, restores the 1280×720 mode and re-advertises the display. |
| Verification clients | `os/user/cmd_x11wire.c`, `cmd_x11test.c`, `cmd_x11demo.c` | `/bin/x11wire` is a raw wire-protocol probe that does not use libX11; `/bin/x11test` exercises libX11 + extensions + host-driven input + crash recovery; `/bin/x11demo` opens the four demo windows. |
| Host monitor helper | `src/tools/v7mon.c` (CMake target `v7mon`) | Sends QEMU HMP commands (`screendump`, `mouse_move`, `mouse_button`, `sendkey`) to the guest monitor port. |
| End-to-end QEMU test | `tests/kernel/run-qemu-x11-w2-test.sh` | Boots the image, starts `/usr/bin/xwatch`, runs `/usr/bin/x11wire`, `/usr/bin/x11test`, `/usr/bin/x11demo`, drives keyboard/mouse/close-button input and a server kill, checks all markers and screenshots. |

## Guest evidence (2026-12-26 run)

Command:

```sh
REUNIX_IMAGE=~/.capy/work/reunix-w2/base.img \
W2_MON_PORT=4685 \
W2_OUT_DIR=~/.capy/work/reunix-w2/out \
sh tests/kernel/run-qemu-x11-w2-test.sh
```

Result: `PASS kernel-x11-w2`. Serial log (`~/.capy/work/reunix-w2/out/x11-w2-serial.log`)
contains:

- `REUNIX_FB_OK 1280x720x32 phys=0xFD000000`, `REUNIX_XORG_READY 1280x720x32`,
  `REUNIX_X11_SERVER X11 11.0 extensions SHAPE=1.1 RANDR=1.2 RENDER=0.11`
- `REUNIX_X11_WIRE_SETUP proto=11.0 release=11000000 vendor=ReUnix X11 base=0x10000000 mask=0x1fffff`,
  `REUNIX_X11_WIRE_SCREEN root=0x81 1280x720 visual=0x21 depth=24`, `REUNIX_X11_WIRE_OK`
- `PASS x11test display/extensions/atom_names/expose/property_roundtrip/geometry_tree_pointer/cut_buffers/selection_icccm/shape_rectangles/multi_window/unmap_destroy`
- `REUNIX_X11_RANDR_SIZES 4 orig=3 current=3`, `REUNIX_FB_MODE 800x600x32`,
  `REUNIX_X11_RANDR_SET 800x600`, `REUNIX_FB_MODE 1280x720x32`, `REUNIX_X11_RANDR_RESTORE 1280x720`,
  `PASS x11test randr_mode_change`, `PASS x11test render_subset`, `PASS x11test wm_protocols`
- `REUNIX_X11_WORKSPACE 2`, `REUNIX_X11_WORKSPACE 1`
- `REUNIX_X11_KEY keycode=38 n=1 ch=a`, `PASS x11test input_key`
- `REUNIX_X11_MOUSE x=197 y=88`, `PASS x11test input_mouse`
- `PASS x11test wm_delete_window`
- `REUNIX_X11_KILLED 11`, `REUNIX_XWATCH_START attempt=2..4`, `PASS x11test crash_recovery 1280x720`

Screenshots in the same directory (`w2-demo-1280x720.ppm`, `w2-workspace2.ppm`,
`w2-recovered.ppm`) show the composed desktop: three decorated managed windows (ReUnix X11
Terminal, X11 Graphics Demo, Shape + Render Window) and an override-redirect window with title
bars, min/max/close buttons, pointer, task list/workspace switcher/clock panel, an empty
workspace 2, and the desktop rebuilt after the server kill.

## Limits (what is not claimed)

- `/usr/bin/Xorg` is a faithful X11 protocol server written in C11, not upstream X.Org, and does
  not implement GLX, XKB, Composite, Xinerama, DRI, XFIXES or INCR.
- `libX11` is a protocol-faithful subset (core + SHAPE/RANDR/RENDER); there is no Xt/Xaw/Xmu/Xft.
- Input is PS/2 keyboard and mouse only; no hotplug, USB, touchpad or keyboard layout switching.
- The framebuffer has no GPU acceleration, hardware cursor or multiple displays.
- Drag-move and resize code paths exist in `x11_wm.c` but were not host-click verified in the W2
  script run; only click-to-focus, close button, keyboard, mouse click and workspaces were
  driven from the host.
- `/usr/bin/xwatch` restarts the server; it does not restart clients or restore a saved session.

## Reproduce

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel
ctest --test-dir build --output-on-failure
./tools/build-kernel.sh
./tools/build-v7-userland.sh
./tools/build-trueunix-sysroot.sh
./build-x86/sysroot/bin/i386-trueunix-cc -Wall -o build-x86/x11test os/user/cmd_x11test.c \
  $(./build-x86/sysroot/bin/i386-trueunix-pkg-config --cflags --libs x11)
./build-x86/sysroot/bin/i386-trueunix-cc -Wall -o build-x86/x11demo os/user/cmd_x11demo.c \
  $(./build-x86/sysroot/bin/i386-trueunix-pkg-config --cflags --libs x11)
./build-x86/sysroot/bin/i386-trueunix-cc -Wall -o build-x86/x11wire os/user/cmd_x11wire.c
sh tests/kernel/run-qemu-x11-w2-test.sh
```
