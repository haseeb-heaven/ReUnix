# Architecture evaluation

Constraint: UDE keeps desktop session, WM, focus/stacking/input routing, compositor and
framebuffer presentation.

## A. X11R5 server integrated with UDE
The X server would have to run as a component while UDE owns input and windows, or the
X server would own input/stacking for X clients. The server needs a transport
(sockets/STREAMS), `select()`, timers and a DDX. That duplicates the window-manager and
input authority UDE must keep, and `twm` would be the X-side WM unless suppressed.
Technically possible only after major kernel and userland work; not viable now.

## B. Native UDE rendering with selective X11 libraries
Xt/Xaw/Xol are clients of an X server: they speak the X protocol through Xlib. Without a
server they cannot render. Reusing only non-protocol code would leave very little beyond
font parsing and some geometry helpers.

## Decision
Keep native UDE as the desktop. Use X11R5 as a reference for widget layout, BDF font
handling and DDX separation, not as a linked dependency. A hybrid is not viable until a
server-side transport and an in-process X server subset exist. `twm` is explicitly not
adopted.
