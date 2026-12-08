# Architecture decision

UDE stays the native framebuffer desktop. Xfce is used as a design and format
reference only; no Xfce runtime code is linked into ReUnix.

Rationale: the mandated constraints exclude X11, Wayland, GTK, GLib and D-Bus, and
all Xfce desktop binaries require at least one of them. Importing source that cannot
compile or run would violate the rule against mockup ports.

Native work continues in `gui/ude` against the V7 framebuffer, input devices and
window manager already present.
