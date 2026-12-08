# Reuse inventory

No Xfce source file has been imported. Nothing below is claimed as ported.

Candidate (class E) reuse, subject to exact revision pinning and licence review:
- `.desktop` entry format used by garcon/exo: Name, Exec, Icon, Categories, Terminal, MimeType.
- Menu hierarchy XML (`xfce-applications.menu`) for launcher categories.
- Icon theme `index.theme` metadata.
- xfconf XML config shape for settings serialisation.
- Tumbler thumbnail cache naming/layout ideas.

Rejected for runtime reuse: every GTK3 widget, X11 backend, Wayland path, D-Bus service
and GLib container dependency. A ReUnix compatibility layer for GLib/GObject/GTK/X11
is explicitly out of scope and would be larger than ReUnix itself.

Native UDE already parses app catalogs, desktop-ish entries, directories, config files
and clipboard/history state without these libraries.
