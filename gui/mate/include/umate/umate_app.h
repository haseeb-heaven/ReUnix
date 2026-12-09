/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#ifndef UMATE_APP_H
#define UMATE_APP_H

#include <stdbool.h>
#include <stdint.h>

#include "umate/umate_gfx.h"
#include "umate/umate_wm.h"

#define UMATE_MAX_APPS 20

typedef enum umate_app_cat {
    UMATE_CAT_SYSTEM = 0,
    UMATE_CAT_ACCESSORIES = 1,
    UMATE_CAT_GRAPHICS = 2,
    UMATE_CAT_OFFICE = 3,
    UMATE_CAT_COUNT = 4
} umate_app_cat;

typedef struct umate_app {
    const char *id;
    const char *title;
    const char *subtitle;
    umate_app_cat cat;
    int win_id;
    int def_w;
    int def_h;
    void (*open_cb)(struct umate_app *app);
    void (*draw_cb)(struct umate_app *app, umate_canvas *cv, int x, int y, int w, int h);
    void (*click_cb)(struct umate_app *app, int rx, int ry, int btn, bool dbl);
    void (*key_cb)(struct umate_app *app, uint16_t key, char ascii, uint8_t mods);
    void (*tick_cb)(struct umate_app *app);
    void (*close_cb)(struct umate_app *app);
    void *data;
} umate_app;

void umate_app_register(umate_app *app);
int umate_app_count(void);
umate_app *umate_app_at(int index);
umate_app *umate_app_find(const char *id);
umate_app *umate_app_from_win(int win_id);
void umate_app_launch(const char *id);
void umate_app_close_win(int win_id);

umate_wm *umate_shell_wm(void);
void umate_shell_mark_dirty(void);
uint32_t umate_shell_ticks_ms(void);
int umate_shell_fb_fd(void);

/* Cross-app integration entry points */
void umate_editor_open_path(const char *path);
void umate_viewer_open_path(const char *path);
void umate_archive_open_path(const char *path);
void umate_sysmon_open_tasks(void);
void umate_terminal_run(const char *cmd);

/* App registrations */
void umate_files_register(void);
void umate_terminal_register(void);
void umate_editor_register(void);
void umate_sysmon_register(void);
void umate_diskusage_register(void);
void umate_archive_register(void);
void umate_calc_register(void);
void umate_calendar_register(void);
void umate_viewer_register(void);
void umate_paint_register(void);
void umate_screenshot_register(void);
void umate_settings_register(void);

#endif
