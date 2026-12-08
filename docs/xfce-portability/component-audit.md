# Xfce 4.20 component audit

Reference: https://gitlab.xfce.org/xfce/ (Xfce 4.20). Classifications follow the assignment scale
(A minimal, B small shim, C substantial, D not practical, E assets/formats/algorithms only).
No Xfce source has been imported; this audit records dependency reality before any import.

| Component | Language | Core deps | X11/Wayland | GTK/GLib | Class |
| --- | --- | --- | --- | --- | --- |
| xfwm4 | C | libX11, Xext, Xrender, GLib | X11 | GLib | D |
| xfce4-panel | C | GTK3, GLib, GIO, libwnck | X11/Wayland | GTK3 | D |
| xfdesktop | C | GTK3, GLib, GIO | X11/Wayland | GTK3 | D |
| thunar | C | GTK3, GLib, GIO, exo | X11 | GTK3 | D |
| xfce4-session | C | GTK3, GLib, D-Bus | X11 | GTK3 | D |
| xfce4-settings | C | GTK3, GLib, D-Bus, xfconf | X11 | GTK3 | D |
| xfce4-appfinder | C | GTK3, GLib, garcon | X11 | GTK3 | D |
| xfce4-terminal | C | GTK3, GLib, VTE | X11 | GTK3 | D |
| garcon | C | GLib, GIO | - | GLib | E (menu/desktop-entry formats) |
| exo | C | GLib, GIO, GTK | X11 | GLib/GTK | E (desktop-entry parsing) |
| libxfce4util | C | GLib | - | GLib | D |
| libxfce4windowing | C | GLib, Wayland/X11 | both | GLib | D |
| xfconf | C | GLib, GDBus | - | GLib | E (config file format) |
| tumbler | C | GLib, GIO, plugins | - | GLib | E (thumbnail cache layout) |
| xfce4-notifyd | C | GTK3, GLib, D-Bus | X11 | GTK3 | D |

Every runtime component depends on GTK3/GLib or X11/Wayland/D-Bus, which the
architecture constraints forbid. Only file formats and algorithms (E) are candidates.
