# ReUnix UDE Desktop Shell

ReUnix UDE provides a modern pure-C11 desktop shell on top of Research Unix V7:

- **Configurable panels and docks** (`gui/ude/desktop.c`, `gui/ude/widgets.c`): Top panel and bottom dock visibility (`panel_visible`, `dock_visible`), workspace switcher, and window list.
- **System tray & status** (`gui/ude/desktop.c`): Live RTC clock (`UTC+05:30` default or `UTC`), memory telemetry, notification badge, and quick settings trigger.
- **Notification service & center** (`gui/ude/notification.c`, `gui/ude/include/ude/ude_notification.h`): Bounded queue (`UDE_NOTIFICATION_MAX`), unread counter, timed popup banner, Do Not Disturb, mark-all-read, dismiss, and clear.
- **Quick Settings & Nuklear overlays** (`gui/ude/ude_nuklear.c`, `gui/ude/include/ude/ude_nuklear.h`): Fixed-pool (`nk_init_fixed`) + `ude_font` (`nk_user_font`) backend rendering Nuklear draw commands through `ude_fb_*` on both host and freestanding V7/x86.
- **Global keyboard shortcuts** (`gui/ude/shortcut.c`, `gui/ude/include/ude/ude_shortcut.h`): Configurable keycode/character + modifier bindings mapped to `ude_desktop_action`.

## Verification

- Host tests: `tests/ude/test_shell_features.c` (`ude-shell-features` in CTest and `shell-features` in `ude-tests`).
- V7/x86 image: compiled into `/usr/bin/ude` via `tools/build-ude.sh` and verified in QEMU (`1280x720`).
