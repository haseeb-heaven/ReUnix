# UDE GUI architecture

UDE (Unix Desktop Environment) is a desktop layer over the original Research Unix userland. The first implementation should remain small enough for V7’s memory and process limits.

## Preferred dependency set

- **Nuklear:** tracked at `vendor/third_party/nuklear/`; used for selected interactive overlays only (see "Rendering split" below).
- **stb_truetype:** optional font rasterization source; no hidden OS services.
- **stb_image:** optional image decoding for wallpaper and icons.
- **uthash:** optional small C data structures where a bounded static table is insufficient.
- **microui:** optional minimal widget layer candidate for an even smaller first desktop slice.

These libraries are not the operating system or userland. Their original licenses and revisions are recorded in `THIRD_PARTY.md` and `vendor/third_party/`.

## Rendering split

UDE deliberately mixes two rendering paths:

- **ReUnix-native drawing** (`ude_fb_*`, `compositor.c`, `wm.c`, `desktop.c`): the desktop background, panels, icons, window decorations, compositor, and custom overlays. This path owns pixels and window geometry and works on the raw framebuffer.
- **Nuklear** (`ude_nuklear.c`): interactive widget clusters inside selected overlays such as the launcher menu, quick settings, lock dialog, devices list, and Nuklear Studio. Nuklear's draw commands are rendered through the same `ude_fb_*` primitives; it does not own the desktop or window manager.

`UDE_NUKLEAR_AVAILABLE` is defined for both the host CMake build and the freestanding V7/x86 UDE build, so behavior is the same on both targets. The split is a design choice, not a build limitation.

There is no existing desktop environment in the collected material that can be dropped into V7 unchanged. Full modern desktop environments assume modern kernels, shared libraries, graphics stacks, and system calls unavailable in V7. UDE is therefore the native desktop layer, built incrementally over V7 interfaces.

## Avoiding new system calls

The GUI should initially use existing V7 calls: `fork`, `exec`, `wait`, `exit`, `open`, `close`, `read`, `write`, `stat`, `chdir`, `ioctl`, `pipe`, and the existing TTY interfaces. A graphical terminal launches the original `sh`; a file manager uses filesystem interfaces directly and invokes original utilities for operations where that preserves semantics.

Kernel additions should be limited to hardware access that V7 cannot provide, such as a validated framebuffer and input devices. Each addition must have a compatibility fallback or a clear feature boundary.

