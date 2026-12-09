/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_app.h"
#include "umate/umate_fs.h"
#include "umate/umate_theme.h"
#include "reunix/v7_devices.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

void umate_shell_run(int fb_descriptor, int mouse_fd, int kbd_fd);

static void drop_privileges_to_reunix(void)
{
    char buf[512];
    int n;

    if (v7_getuid() != 0)
        return;
    n = umate_fs_readfile("/etc/passwd", buf, (int)sizeof(buf) - 1);
    if (n > 0) {
        char *line;
        buf[n] = '\0';
        line = strstr(buf, "reunix:");
        if (line != NULL) {
            int uid = 1000;
            int gid = 1000;
            char *p = strchr(line, ':');
            if (p != NULL) p = strchr(p + 1, ':');
            if (p != NULL) {
                uid = atoi(p + 1);
                p = strchr(p + 1, ':');
                if (p != NULL)
                    gid = atoi(p + 1);
            }
            (void)v7_setgid(gid);
            (void)v7_setuid(uid);
            (void)umate_fs_chdir("/home/reunix");
            return;
        }
    }
    (void)v7_setgid(1000);
    (void)v7_setuid(1000);
    (void)umate_fs_chdir("/home/reunix");
}

static void load_user_config(void)
{
    char buf[256];
    umate_config cfg;
    int n;

    umate_config_defaults(&cfg);
    n = umate_fs_readfile("/home/reunix/.umate.conf", buf, (int)sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        umate_config_parse(buf, &cfg);
    }
    umate_theme_set(cfg.theme_index);
    umate_wall_set(cfg.wall_index);
}

int main(int argc, char **argv)
{
    struct reunix_fb_info fb_info;
    int fb_fd;
    int mouse_fd;
    int kbd_fd;

    (void)argc;
    (void)argv;

    fb_fd = v7_open("/dev/fb0", V7_O_RDWR);
    if (fb_fd < 0)
        return 1;
    memset(&fb_info, 0, sizeof(fb_info));
    if (v7_ioctl(fb_fd, REUNIX_FB_IOCTL_GET_INFO, &fb_info) < 0 || fb_info.width == 0U) {
        (void)v7_close(fb_fd);
        return 1;
    }

    drop_privileges_to_reunix();
    load_user_config();

    mouse_fd = v7_open("/dev/mouse", V7_O_RDONLY);
    kbd_fd = v7_open("/dev/kbd", V7_O_RDONLY);

    umate_files_register();
    umate_terminal_register();
    umate_editor_register();
    umate_sysmon_register();
    umate_diskusage_register();
    umate_archive_register();
    umate_calc_register();
    umate_calendar_register();
    umate_viewer_register();
    umate_paint_register();
    umate_screenshot_register();
    umate_settings_register();

    umate_shell_run(fb_fd, mouse_fd, kbd_fd);
    return 0;
}
