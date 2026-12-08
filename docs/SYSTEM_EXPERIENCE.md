# ReUnix UDE System Experience

ReUnix UDE integrates session management, device discovery, search, recent files, clipboard history, multi-monitor layout, and window rules in pure C11:

- **Session save/restore & lock screen** (`gui/ude/session.c`, `gui/ude/include/ude/ude_session.h`): Captures window layout (`ude_session_capture`), persists/reloads session files (`ude_session_save`, `ude_session_load`), and provides lock/unlock authentication (`ude_session_lock`, `ude_session_unlock`).
- **Removable & mounted devices** (`gui/ude/devices.c`, `gui/ude/include/ude/ude_devices.h`): Scans mounted/removable device paths (`ude_devices_scan`, `ude_devices_get`, `ude_devices_count`).
- **Global search & recent files** (`gui/ude/search.c`, `gui/ude/include/ude/ude_search.h`): Bounded directory search (`ude_search_run`) and persistent recent-file tracking (`ude_recent_add`, `ude_recent_save`, `ude_recent_load`).
- **Clipboard history** (`gui/ude/include/ude/ude_clipboard.h`, `gui/ude/platform_host.c`, `gui/ude/platform_v7.c`): Bounded ring of recent clipboard entries (`ude_clipboard_history_count`, `ude_clipboard_history_get`, `ude_clipboard_history_activate`, `ude_clipboard_history_clear`).
- **Multi-monitor layout** (`gui/ude/monitor.c`, `gui/ude/include/ude/ude_monitor.h`): Add/remove monitors, set primary, arrange horizontally, and query coordinates.
- **Window rules** (`gui/ude/wm.c`, `gui/ude/include/ude/ude_wm.h`): Pattern-based rules (`ude_wm_add_rule`, `ude_wm_clear_rules`) assigning workspace, always-on-top, and maximize state on creation.

## Verification

- Host tests: `tests/ude/test_system_experience.c` (`ude-system-experience` in CTest and `system-experience` in `ude-tests`).
