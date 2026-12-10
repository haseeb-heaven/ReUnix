# MATE Desktop Bring-Up Handoff

State of the genuine upstream MATE build on branch `feat/mate-att-unix`
(worktree `ReUnix-worktrees/modern-ude`) at the end of the last bring-up session.

## Verified milestones (all pushed, all OpenQodex reviewed)

- True Unix sysroot: `posix_shim`, GLib/GObject/GIO, Cairo, Pango, GTK+ 3, X11,
  D-Bus, GdkPixbuf, dconf adapters, all verified in QEMU
  (`PASS kernel-glib-cairo`, `PASS kernel-gtk3`, `PASS kernel-libdbus`,
  `PASS kernel-x11-fb`).
- Kernel `AF_INET` loopback `SOCK_STREAM`/`SOCK_DGRAM` (`PASS kernel-af-inet`).
- `i386-trueunix-cc` links static executables and `-shared` ET_DYN libraries
  (`PASS kernel-elf-dlopen` with a wrapper-built `libutest.so`).
- GObject type system, properties, signals, `G_DEFINE_TYPE(_WITH_PRIVATE)`,
  `G_DEFINE_TYPE_WITH_CODE`, `G_ADD_PRIVATE`, `G_DEFINE_BOXED_TYPE`.
- GObject-based GTK widget hierarchy (`GtkWidget` is a `GObject`; class vtables
  for widget/container/menu-item).

## Current build state

`./tools/build-mate-upstream.sh --module mate-desktop` (upstream MATE 1.29.4)
passes Meson configure. The library sources compile except the surfaces listed
below. Ninja stops at the first failure batch, so always compile a file directly
with `-ferror-limit=0` to see its full error list, e.g.:

```sh
cd build-mate/mate-desktop
cmd=$(ninja -t commands libmate-desktop/libmate-desktop-2.so.17.1.4.p/FILE.c.o | tail -1)
eval "$cmd -ferror-limit=0"
```

## Remaining missing surface in mate-desktop (grouped)

- GTK widget/dialog/button/image: `GtkDialog`, `GtkDialogClass`,
  `GtkResponseType`, `GTK_RESPONSE_OK`, `GTK_TYPE_DIALOG`, `gtk_dialog_run`,
  `gtk_dialog_add_action_widget`, `gtk_dialog_get_content_area`,
  `GtkImage`, `GtkButton`, `GtkIconSize`, `GTK_ICON_SIZE_BUTTON`,
  `gtk_button_new_with_mnemonic`, `gtk_button_set_image`,
  `gtk_image_new_from_icon_name`, `gtk_widget_get_allocated_width/height`,
  `gtk_widget_grab_focus`, `GtkBoxClass`.
- GTK misc: `GtkDirectionType` + `GTK_DIR_*`, `GTK_TYPE_DIRECTION_TYPE`,
  `GtkBuilder`/`GtkBuildable`/`GtkBuildableIface`, `GtkBindingSet`,
  `gtk_binding_set_by_class`, `gtk_binding_entry_add_signal`,
  `gtk_style_context_add_class`, `gtk_render_focus`.
- GDK: `GdkEventButton`/`GdkEventMotion`/`GdkEventGrabBroken`,
  `GdkWindowAttr` + `gdk_window_new`, `GDK_BUTTON_PRIMARY`,
  `gdk_event_get_device`, `gdk_device_get_seat`, `gdk_monitor_get_model`,
  `gdk_monitor_get_manufacturer`, `gdk_window_set_user_data`.
- GIO: sub-headers `gio/gsettings.h`, `gio/gfile.h`, `gio/gdbus.h`;
  `GAsyncReadyCallback`; real `GSettings` schema plumbing.
- GLib/GObject: `G_TYPE_ENUM`, `G_PI`, more `GParamSpec` flags.
- Cairo: `CAIRO_FORMAT_RGB24`, `cairo_new_path`, `cairo_arc`,
  `cairo_image_surface_create_for_data`, `cairo_format_stride_for_width`.
- libc/math: `atan2`.

## Next steps, in order

1. Close the surface above until every `mate-desktop` library source compiles.
2. Link `libmate-desktop-2.so` with `i386-trueunix-cc -shared` and install it
   into the sysroot.
3. Walk the rest of `BUILD_ORDER` in `tools/build-mate-upstream.sh`
   (`mate-menus`, `mate-settings-daemon`, `marco`, `mate-panel`,
   `mate-session-manager`, `mate-control-center`, `caja`, `pluma`,
   `mate-terminal`, ...), filling each module's gaps.
4. Boot the image with `/usr/bin/Xorg` plus the first genuine MATE binary in
   QEMU and add a QEMU regression script per component, following the existing
   `tests/kernel/run-qemu-*.sh` pattern.

## Rules

- Genuine upstream MATE from `https://github.com/mate-desktop` only; no custom
  desktop. Compatibility layers live in `os/user/` marked as ReUnix project code.
- Keep upstream sources unmodified (`reunix-materials/third_party/mate/`).
- Never claim a component works without a build and a QEMU runtime test.
