/* ReUnix project code; not part of original Research Unix V7.
 *
 * USysInfo: Dedicated System & Hardware Information Dashboard reading
 * real kernel telemetry via /dev/fb0 ioctls and V7 syscalls.
 */

#include <nano-X.h>

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <v7_sys.h>

#include "mw/mw_auth.h"
#include "mw/mw_theme.h"
#include "mw/mw_ui.h"
#include "mw/mw_v7host.h"
#include "reunix/v7_devices.h"

#define SYSINFO_W 540
#define SYSINFO_H 360

static mw_app sysinfo_app;

static void sysinfo_draw(mw_app *app)
{
    const mw_theme_palette *th = mw_theme_current();
    GR_WINDOW_ID wid = app->wid;
    struct reunix_mem_info minfo;
    struct reunix_cpu_stat cstat;
    mw_passwd_entry uent;
    char line[80];
    int fd;
    uint32_t total_mib = 0;
    uint32_t used_mib = 0;
    uint32_t uptime_s = 0;
    uint32_t procs = 0;
    const char *uname = "reunix";
    const char *uhome = "/home/reunix";

    if (mw_auth_find_uid(MW_AUTH_PASSWD_PATH, v7_getuid(), &uent)) {
        uname = uent.name;
        uhome = uent.home;
    }

    memset(&minfo, 0, sizeof(minfo));
    memset(&cstat, 0, sizeof(cstat));
    fd = v7_open("/dev/fb0", V7_O_RDONLY);
    if (fd >= 0) {
        if (v7_ioctl(fd, REUNIX_FB_IOCTL_GET_MEM_INFO, &minfo) == 0 &&
            minfo.usable_pages > 0U) {
            total_mib = (minfo.usable_pages * (minfo.page_size / 1024U)) / 1024U;
            used_mib = (minfo.used_pages * (minfo.page_size / 1024U)) / 1024U;
        }
        if (v7_ioctl(fd, REUNIX_FB_IOCTL_GET_CPU_STAT, &cstat) == 0) {
            uptime_s = cstat.uptime_seconds;
            procs = cstat.total_procs;
        }
        (void)v7_close(fd);
    }

    mw_fill_rect(wid, mw_gc, 0, 0, SYSINFO_W, SYSINFO_H, th->panel);
    mw_fill_rect(wid, mw_gc, 0, 0, SYSINFO_W, 38, th->card);
    mw_fill_rect(wid, mw_gc, 0, 36, SYSINFO_W, 2, th->accent);
    mw_draw_reunix_logo(wid, mw_gc, 14, 7, 24);
    mw_draw_text(wid, mw_gc, 48, 11, "ReUnix System Information", th->panel_text);

    mw_fill_rect(wid, mw_gc, 16, 52, SYSINFO_W - 32, 136, th->card);
    mw_frame_rect(wid, mw_gc, 16, 52, SYSINFO_W - 32, 136, th->card_border);
    mw_draw_text(wid, mw_gc, 28, 62, "Operating System & Architecture", th->accent);
    mw_draw_text(wid, mw_gc, 28, 86, "OS: ReUnix 0.0.4 (UDE on Nano-X)", th->panel_text);
    mw_draw_text(wid, mw_gc, 28, 108, "Kernel: Research Unix V7 (IA-32 / 32-bit x86)", th->panel_text);
    mw_draw_text(wid, mw_gc, 28, 130, "Display: 1280x720x32 TrueColor (Bochs VBE LFB)", th->panel_text);
    (void)snprintf(line, sizeof(line), "User: %s (UID %d)  Home: %s", uname, v7_getuid(), uhome);
    mw_draw_text_limited(wid, mw_gc, 28, 154, line, 58, th->muted);

    mw_fill_rect(wid, mw_gc, 16, 200, SYSINFO_W - 32, 116, th->card);
    mw_frame_rect(wid, mw_gc, 16, 200, SYSINFO_W - 32, 116, th->card_border);
    mw_draw_text(wid, mw_gc, 28, 210, "Hardware & Runtime Telemetry", th->accent);
    (void)snprintf(line, sizeof(line), "Physical RAM: %u MiB usable  (%u MiB used)",
                   (unsigned)total_mib, (unsigned)used_mib);
    mw_draw_text(wid, mw_gc, 28, 234, line, th->panel_text);
    (void)snprintf(line, sizeof(line), "Uptime: %u sec   Active Kernel Procs: %u",
                   (unsigned)uptime_s, (unsigned)procs);
    mw_draw_text(wid, mw_gc, 28, 258, line, th->panel_text);
    mw_draw_text(wid, mw_gc, 28, 282, "Theme: Check USettings | Process/Disk: UMonitor", th->muted);

    mw_draw_button(wid, mw_gc, SYSINFO_W - 116, SYSINFO_H - 36, 100, 26, "Refresh", false, true);
    GrFlush();
}

static void sysinfo_event(mw_app *app, GR_EVENT *event)
{
    if (event->type == GR_EVENT_TYPE_EXPOSURE && event->exposure.wid == app->wid) {
        sysinfo_draw(app);
    } else if (event->type == GR_EVENT_TYPE_BUTTON_DOWN && event->button.wid == app->wid) {
        GrSetFocus(app->wid);
        sysinfo_draw(app);
    }
}

static void sysinfo_open(mw_app *app)
{
    app->x = 320;
    app->y = 140;
    if (!mw_app_window(app, GR_WM_PROPS_APPFRAME | GR_WM_PROPS_CAPTION |
                                GR_WM_PROPS_CLOSEBOX | GR_WM_PROPS_NOAUTOMOVE,
                       SYSINFO_W, SYSINFO_H, MW_COLOR_PANEL))
        return;
    sysinfo_draw(app);
}

void mw_sysinfo_register(void)
{
    memset(&sysinfo_app, 0, sizeof(sysinfo_app));
    sysinfo_app.id = "sysinfo";
    sysinfo_app.title = "USysInfo";
    sysinfo_app.subtitle = "Hardware & OS dashboard";
    sysinfo_app.open_window = sysinfo_open;
    sysinfo_app.draw = sysinfo_draw;
    sysinfo_app.event = sysinfo_event;
    mw_app_register(&sysinfo_app);
}
