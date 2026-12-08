# ReUnix UDE Customization and Accessibility

ReUnix UDE supports desktop customization, persistent configuration, display management, and accessibility options in pure C11:

- **Wallpaper selection** (`gui/ude/desktop.c`, `gui/ude/include/ude/ude_desktop.h`): Preset gradient wallpapers (`Theme Default`, `Slate Horizon`, `Ocean Dusk`, `Amber Dawn`) selectable via `ude_desktop_set_wallpaper()` and persisted under the `wallpaper` settings key.
- **Icon themes** (`gui/ude/icons.c`, `gui/ude/include/ude/ude_icons.h`): Multiple built-in icon theme palettes (`ude_icon_theme_at`, `ude_icon_theme_by_name`, `ude_icon_theme_color`).
- **Panel & desktop widgets** (`gui/ude/widgets.c`, `gui/ude/include/ude/ude_widgets.h`): Clock, system, notes, and search widgets with enable/toggle and per-monitor placement.
- **Persistent desktop configuration** (`gui/ude/settings.c`, `gui/ude/include/ude/ude_settings.h`): Key-value persistence (`ude_settings_save`, `ude_settings_load`, `ude_settings_get_*`, `ude_settings_set_*`).
- **Display & resolution management** (`gui/ude/monitor.c`, `gui/ude/include/ude/ude_monitor.h`): Multi-monitor layout, supported mode validation, resolution, rotation, and horizontal arrangement.
- **Input & accessibility preferences** (`gui/ude/include/ude/ude_desktop.h`): `text_scale`, `pointer_speed`, `high_contrast`, `reduce_motion`, and `night_light`.

## Verification

- Host tests: `tests/ude/test_customization.c` (`ude-customization` in CTest and `customization` in `ude-tests`).
