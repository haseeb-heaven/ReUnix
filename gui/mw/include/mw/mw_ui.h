/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_UI_H
#define MW_UI_H

#include <nano-X.h>
#include <stdbool.h>
#include <stdint.h>

#include "mw/mw_wm.h"

#define MW_SCREEN_WIDTH 1280
#define MW_SCREEN_HEIGHT 720
#define MW_PANEL_HEIGHT 38
#define MW_MAX_APPS 20

/* KDE Breeze-Dark inspired palette. */
#define MW_COLOR_DESKTOP GR_RGB(22, 34, 52)
#define MW_COLOR_DESKTOP_DEEP GR_RGB(14, 21, 34)
#define MW_COLOR_DESKTOP_HI GR_RGB(42, 68, 102)
#define MW_COLOR_PANEL GR_RGB(28, 32, 40)
#define MW_COLOR_PANEL_HI GR_RGB(44, 50, 62)
#define MW_COLOR_PANEL_TEXT GR_RGB(232, 236, 244)
#define MW_COLOR_CARD GR_RGB(30, 36, 46)
#define MW_COLOR_CARD_BORDER GR_RGB(62, 74, 94)
#define MW_COLOR_BUTTON GR_RGB(48, 55, 68)
#define MW_COLOR_BUTTON_HI GR_RGB(64, 74, 92)
#define MW_COLOR_MENU GR_RGB(36, 41, 51)
#define MW_COLOR_MENU_TEXT GR_RGB(234, 238, 246)
#define MW_COLOR_WINDOW GR_RGB(240, 243, 247)
#define MW_COLOR_TOOLBAR GR_RGB(224, 229, 236)
#define MW_COLOR_TEXT GR_RGB(28, 34, 44)
#define MW_COLOR_MUTED GR_RGB(122, 134, 152)
#define MW_COLOR_SELECT GR_RGB(42, 122, 198)
#define MW_COLOR_ACCENT GR_RGB(61, 174, 233)
#define MW_COLOR_TERM_BG GR_RGB(12, 16, 22)
#define MW_COLOR_TERM_FG GR_RGB(130, 238, 172)
#define MW_COLOR_TERM_DIM GR_RGB(90, 168, 130)
#define MW_COLOR_BORDER GR_RGB(168, 178, 192)
#define MW_COLOR_ICON GR_RGB(52, 128, 206)
#define MW_COLOR_SUCCESS GR_RGB(46, 178, 106)
#define MW_COLOR_WARNING GR_RGB(232, 174, 58)
#define MW_COLOR_DANGER GR_RGB(214, 76, 76)

struct mw_app;

/* A desktop application instance.  Fixed table, no dynamic allocation. */
typedef struct mw_app {
    const char *id;
    const char *title;
    const char *subtitle;
    GR_WINDOW_ID wid;
    bool open;
    bool hidden_from_menu;
    int x;
    int y;
    int width;
    int height;
    void (*open_window)(struct mw_app *app);
    void (*draw)(struct mw_app *app);
    void (*event)(struct mw_app *app, GR_EVENT *event);
    void (*tick)(struct mw_app *app);
    void (*close)(struct mw_app *app);
    void *data;
} mw_app;

/* Shared graphics context and fixed font. */
extern GR_GC_ID mw_gc;
extern GR_FONT_ID mw_font;
extern int mw_char_width;
extern int mw_char_height;

/* Session log at /tmp/mw.log. */
void mw_debug_log(const char *text);

/* Wall-clock seconds adjusted by /etc/reunix_tz (UTC when absent). */
int32_t mw_local_time(int32_t *out);

/* UI setup after GrOpen(). */
void mw_ui_init(void);
int mw_text_width(const char *text);

/* Drawing helpers. */
void mw_fill_rect(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int width, int height,
                  GR_COLOR color);
void mw_frame_rect(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int width, int height,
                   GR_COLOR color);
void mw_draw_text(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, const char *text,
                  GR_COLOR color);
void mw_draw_text_limited(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, const char *text,
                         int max_chars, GR_COLOR color);
void mw_draw_text_right(GR_WINDOW_ID wid, GR_GC_ID gc, int right_x, int y, const char *text,
                        GR_COLOR color);
void mw_draw_gradient_v(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int width, int height,
                        GR_COLOR top, GR_COLOR bottom, int bands);
void mw_draw_button(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int width, int height,
                    const char *label, bool active, bool accent);
void mw_draw_icon_glyph(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int size,
                        const char *id);
void mw_draw_reunix_logo(GR_WINDOW_ID wid, GR_GC_ID gc, int x, int y, int size);
void mw_ui_redraw_all(void);

/* App registry. */
void mw_app_register(mw_app *app);
int mw_app_count(void);
mw_app *mw_app_at(int index);
mw_app *mw_app_find(const char *id);
mw_app *mw_app_from_window(GR_WINDOW_ID wid);
int mw_app_index_of(const mw_app *app);
mw_wm_state *mw_wm(void);
void mw_app_launch(const char *id);
void mw_app_focus(mw_app *app);
void mw_app_minimize(mw_app *app);
void mw_app_restore(mw_app *app);
void mw_app_toggle_maximize(mw_app *app);
void mw_app_snap(mw_app *app, mw_wm_snap_zone zone);
void mw_app_sync_all_wm(void);
void mw_app_close(mw_app *app);

/* Create a managed application window (decorated by NanoWM). */
bool mw_app_window(mw_app *app, GR_WM_PROPS props, int width, int height, GR_COLOR background);

/* Desktop shell (panel, menu, icons, taskbar, widgets). */
void mw_desktop_init(void);
void mw_desktop_event(GR_EVENT *event);
bool mw_desktop_handle_global_key(GR_EVENT *event);
void mw_desktop_tick(void);
void mw_desktop_raise_panel(void);
void mw_desktop_panel_changed(void);
void mw_desktop_redraw_all(void);
void mw_desktop_set_wallpaper_path(const char *path);
const char *mw_desktop_wallpaper_path(void);

/* Applications. */
void mw_terminal_register(void);
void mw_fileman_register(void);
void mw_editor_register(void);
void mw_archive_register(void);
void mw_calendar_register(void);
void mw_calc_register(void);
void mw_sysmon_register(void);
void mw_clock_register(void);
void mw_about_register(void);
void mw_settings_register(void);
void mw_viewer_register(void);
void mw_paint_register(void);
void mw_screenshot_register(void);
void mw_sysinfo_register(void);
void mw_diskusage_register(void);
void mw_docview_register(void);

/* Entry points used by the file manager and screenshot/paint apps. */
void mw_editor_open_path(const char *path);
void mw_archive_open_path(const char *path);
void mw_viewer_open_path(const char *path);
void mw_terminal_run_command(const char *cmd);
void mw_sysmon_open_processes(void);

#endif
