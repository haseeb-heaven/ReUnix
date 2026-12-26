/* ReUnix project code; not part of original Research Unix V7 or AT&T System V sources. */
#ifndef RD_UI_H
#define RD_UI_H

#include "rd.h"

#define RD_PANEL_H 38
#define RD_TITLE_H 34
#define RD_BORDER 5
#define RD_MAX_WINS 24
#define RD_MAX_FILES 96

#define RD_ACTION_FILES 1
#define RD_ACTION_EDITOR 2
#define RD_ACTION_INFO 3
#define RD_ACTION_TERM 4
#define RD_ACTION_VI 5
#define RD_ACTION_ED 6
#define RD_NUM_ACTIONS 6

#define RD_APP_NONE 0
#define RD_APP_FILES 1
#define RD_APP_EDITOR 2
#define RD_APP_INFO 3
#define RD_APP_EXT 9

#define C_BG_DARK RD_RGB(10, 15, 24)
#define C_PANEL_TOP RD_RGB(19, 26, 39)
#define C_PANEL_BOT RD_RGB(13, 18, 28)
#define C_SURFACE RD_RGB(20, 27, 40)
#define C_SURFACE2 RD_RGB(28, 37, 54)
#define C_SURFACE3 RD_RGB(38, 50, 70)
#define C_BORDER RD_RGB(43, 55, 74)
#define C_TEXT RD_RGB(238, 243, 250)
#define C_MUTED RD_RGB(148, 163, 184)
#define C_DIM RD_RGB(100, 116, 139)
#define C_ACCENT RD_RGB(96, 165, 250)
#define C_ACCENT2 RD_RGB(59, 130, 246)
#define C_GREEN RD_RGB(46, 194, 126)
#define C_RED RD_RGB(255, 95, 87)
#define C_YELLOW RD_RGB(254, 188, 46)

typedef struct {
    char name[128];
    int isdir;
    long size;
    long mtime;
} RD_DirEnt;

typedef struct { /* NOSONAR */
    int used;
    int internal;
    int app;
    Window frame;
    Window client;
    int x;
    int y;
    int w;
    int h;
    int cw;
    int ch;
    int maximized;
    int minimized;
    int rx;
    int ry;
    int rw;
    int rh;
    int ignore_unmap;
    int mapping;
    char title[192];
    Canvas title_cv;
    Canvas cv;
    /* files app */
    char cwd[512];
    int sel;
    int last_sel;
    long last_click_ms;
    int scroll;
    /* editor app */
    char ebuf[16384];
    int elen;
    int ecursor;
    int escroll;
    int edirty;
    char epath[512];
    char status[192];
} Win;

typedef struct { /* NOSONAR */
    RApp g;
    int W;
    int H;
    Window desktop_win;
    Window panel_win;
    Window dock_win;
    Window menu_win;
    Canvas desktop_cv;
    Canvas panel_cv;
    Canvas dock_cv;
    Canvas menu_cv;
    Win wins[RD_MAX_WINS];
    int focus;
    int menu_open;
    int menu_hover;
    int menu_btn_x;
    int menu_btn_y;
    int menu_btn_w;
    int menu_btn_h;
    int panel_hover;
    int task_count;
    int task_x[RD_MAX_WINS];
    int task_w[RD_MAX_WINS];
    int task_win[RD_MAX_WINS];
    int dock_hover;
    int dock_x;
    int dock_y;
    int dock_w;
    int dock_h;
    int drag_mode;
    int drag_win;
    int drag_dx;
    int drag_dy;
    int drag_w;
    int drag_h;
    int clicked_win;
    int last_clock_min;
} Desktop;

/* rd_apps.c */
void app_files_init(Win *w);
void app_files_draw(Desktop *dt, int idx);
void app_files_click(Desktop *dt, int idx, int x, int y, int button);
void app_editor_init(Win *w);
void app_editor_draw(Desktop *dt, int idx);
void app_editor_key(Desktop *dt, int idx, XKeyEvent *ev);
void app_info_draw(Desktop *dt, int idx);

/* rd_desktop.c */
long rd_now_ms(void);
void rd_format_size(long sz, char *out, int outsz);
int rd_launch_app(Desktop *dt, int action);
void rd_win_redraw(Desktop *dt, int idx);
void rd_draw_titlebar(Desktop *dt, int idx);
void rd_draw_panel(Desktop *dt);
void rd_draw_dock(Desktop *dt);
void rd_draw_menu(Desktop *dt);
void rd_raise_overlays(Desktop *dt);

#endif
