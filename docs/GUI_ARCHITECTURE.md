# UDE GUI architecture

UDE (Unix Desktop Environment) is a desktop layer over the original Research Unix userland. The first implementation should remain small enough for V7’s memory and process limits. The current desktop shell, widget, theme and Settings layout is documented in [UDE_DESKTOP.md](UDE_DESKTOP.md).

## Preferred dependency set

- **Nuklear:** optional immediate-mode widget layer, used only after its allocator, input, and rendering backends are adapted to V7.
- **stb_truetype:** optional font rasterization source; no hidden OS services.
- **stb_image:** optional image decoding for wallpaper and icons.
- **uthash:** optional small C data structures where a bounded static table is insufficient.
- **microui:** optional minimal widget layer candidate for an even smaller first desktop slice.

These libraries are not the operating system or userland. Their original licenses and revisions must remain in the local materials kit and be recorded before import.

There is no existing desktop environment in the collected material that can be dropped into V7 unchanged. Full modern desktop environments assume modern kernels, shared libraries, graphics stacks, and system calls unavailable in V7. UDE is therefore the native desktop layer, built incrementally over V7 interfaces.

## Avoiding new system calls

The GUI should initially use existing V7 calls: `fork`, `exec`, `wait`, `exit`, `open`, `close`, `read`, `write`, `stat`, `chdir`, `ioctl`, `pipe`, and the existing TTY interfaces. A graphical terminal launches the original `sh`; a file manager uses filesystem interfaces directly and invokes original utilities for operations where that preserves semantics.

Kernel additions should be limited to hardware access that V7 cannot provide, such as a validated framebuffer and input devices. Each addition must have a compatibility fallback or a clear feature boundary.

