# ReUnix Multitasking and Window Management

## Features
1. **Virtual Desktops (#26)**:
   - `ude_window_manager` manages up to `UDE_MAX_WORKSPACES` (6) workspaces (default 4, configurable via `ude_wm_set_workspace_count`).
   - Windows track `workspace`, `workspace_hidden`, `hidden_state`, and `sticky` (visible across all workspaces).
   - Shrinking workspace count reassigns windows on removed workspaces to the last active workspace.
2. **Task Switcher (#27)**:
   - `Alt+Tab` cycles through windows using `ude_wm_focus_next` / `ude_wm_focus_previous` with an interactive switcher overlay in `gui/ude/desktop.c`.
3. **Desktop Overview (#28)**:
   - Overview mode (`overview_open`) presents workspace/window thumbnails for point-and-click switching.
4. **Window Snapping & Tiling (#29)**:
   - `ude_wm_snap_window` supports left, right, top, bottom halves and 4 corner quadrants inside `work_area`.
5. **Show Desktop & Fullscreen (#30)**:
   - `ude_wm_toggle_show_desktop` minimizes and restores all workspace windows; `ude_wm_toggle_fullscreen` toggles `UDE_WINDOW_STATE_FULLSCREEN`.
