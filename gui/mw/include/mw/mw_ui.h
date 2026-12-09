/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_UI_H
#define MW_UI_H

#include <nano-X.h>
#include <stdbool.h>
#include <stdint.h>

#define MW_SCREEN_WIDTH 1280
#define MW_SCREEN_HEIGHT 720
#define MW_PANEL_HEIGHT 30
#define MW_MAX_APPS 16

#define MW_COLOR_DESKTOP GR_RGB(26, 36, 54)
#define MW_COLOR_DESKTOP_DEEP GR_RGB(18, 26, 40)
#define MW_COLOR_DESKTOP_HI GR_RGB(56, 78, 112)
#define MW_COLOR_PANEL GR_RGB(18, 24, 36)
#define MW_COLOR_PANEL_HI GR_RGB(38, 50, 70)
#define MW_COLOR_PANEL_TEXT GR_RGB(226, 232, 242)
#define MW_COLOR_MENU GR_RGB(232, 235, 241)
#define MW_COLOR_MENU_TEXT GR_RGB(22, 28, 38)
#define MW_COLOR_WINDOW GR_RGB(236, 238, 242)
#define MW_COLOR_TEXT GR_RGB(24, 30, 40)
#define MW_COLOR_MUTED GR_RGB(110, 120, 135)
#define MW_COLOR_SELECT GR_RGB(48, 104, 200)
#define MW_COLOR_ACCENT GR_RGB(64, 156, 184)
#define MW_COLOR_TERM_BG GR_RGB(6, 12, 10)
#define MW_COLOR_TERM_FG GR_RGB(112, 232, 148)
#define MW_COLOR_TERM_DIM GR_RGB(64, 148, 92)
#define MW_COLOR_BORDER GR_RGB(140, 150, 165)
#define MW_COLOR_ICON GR_RGB(58, 118, 196)

struct mw_app;

/* A desktop application instance.  Fixed table, no dynamic allocation. */
typedef struct mw_app {
    const char *id;
    const char *title;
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

/* App registry. */
void mw_app_register(mw_app *app);
int mw_app_count(void);
mw_app *mw_app_at(int index);
mw_app *mw_app_find(const char *id);
mw_app *mw_app_from_window(GR_WINDOW_ID wid);
void mw_app_launch(const char *id);
void mw_app_focus(mw_app *app);
void mw_app_close(mw_app *app);

/* Create a managed application window (decorated by NanoWM). */
bool mw_app_window(mw_app *app, GR_WM_PROPS props, int width, int height, GR_COLOR background);

/* Desktop shell (panel, menu, icons, taskbar). */
void mw_desktop_init(void);
void mw_desktop_event(GR_EVENT *event);
void mw_desktop_tick(void);
void mw_desktop_raise_panel(void);
void mw_desktop_panel_changed(void);

/* Applications. */
void mw_terminal_register(void);
void mw_fileman_register(void);
void mw_editor_register(void);
void mw_clock_register(void);
void mw_about_register(void);

/* Editor entry used by the file manager. */
void mw_editor_open_path(const char *path);

#endif
