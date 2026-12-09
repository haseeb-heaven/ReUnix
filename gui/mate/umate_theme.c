/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "umate/umate_theme.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const umate_theme themes[UMATE_THEME_COUNT] = {
    { "MATE TraditionalOk",
      UMATE_RGB(28, 64, 48), UMATE_RGB(16, 42, 32),
      UMATE_RGB(46, 52, 54), UMATE_RGB(68, 76, 78), UMATE_RGB(240, 244, 240),
      UMATE_RGB(135, 165, 86), UMATE_RGB(108, 138, 64), UMATE_RGB(72, 78, 80),
      UMATE_RGB(255, 255, 255), UMATE_RGB(238, 238, 236), UMATE_RGB(34, 38, 40),
      UMATE_RGB(224, 226, 224), UMATE_RGB(142, 148, 144), UMATE_RGB(214, 218, 214),
      UMATE_RGB(135, 165, 86), UMATE_RGB(255, 255, 255), UMATE_RGB(108, 114, 116) },
    { "MATE BlackMATE",
      UMATE_RGB(18, 34, 28), UMATE_RGB(10, 18, 16),
      UMATE_RGB(28, 32, 34), UMATE_RGB(48, 54, 56), UMATE_RGB(228, 234, 230),
      UMATE_RGB(120, 178, 82), UMATE_RGB(78, 122, 52), UMATE_RGB(42, 46, 48),
      UMATE_RGB(244, 248, 244), UMATE_RGB(36, 40, 42), UMATE_RGB(228, 232, 230),
      UMATE_RGB(44, 48, 52), UMATE_RGB(76, 84, 88), UMATE_RGB(56, 62, 66),
      UMATE_RGB(120, 178, 82), UMATE_RGB(18, 22, 18), UMATE_RGB(148, 156, 152) },
    { "MATE Menta",
      UMATE_RGB(24, 56, 46), UMATE_RGB(14, 36, 30),
      UMATE_RGB(42, 48, 46), UMATE_RGB(62, 70, 68), UMATE_RGB(236, 242, 238),
      UMATE_RGB(90, 168, 128), UMATE_RGB(72, 140, 106), UMATE_RGB(64, 70, 68),
      UMATE_RGB(255, 255, 255), UMATE_RGB(244, 246, 245), UMATE_RGB(32, 38, 36),
      UMATE_RGB(228, 232, 230), UMATE_RGB(160, 170, 166), UMATE_RGB(218, 224, 220),
      UMATE_RGB(90, 168, 128), UMATE_RGB(255, 255, 255), UMATE_RGB(108, 118, 114) },
    { "Adwaita Dark",
      UMATE_RGB(24, 34, 48), UMATE_RGB(14, 20, 30),
      UMATE_RGB(30, 30, 32), UMATE_RGB(50, 50, 54), UMATE_RGB(238, 238, 240),
      UMATE_RGB(53, 132, 228), UMATE_RGB(46, 108, 186), UMATE_RGB(46, 46, 50),
      UMATE_RGB(255, 255, 255), UMATE_RGB(36, 36, 40), UMATE_RGB(236, 236, 240),
      UMATE_RGB(48, 48, 52), UMATE_RGB(78, 78, 84), UMATE_RGB(60, 60, 66),
      UMATE_RGB(53, 132, 228), UMATE_RGB(255, 255, 255), UMATE_RGB(150, 150, 158) },
    { "Adwaita Light",
      UMATE_RGB(42, 74, 112), UMATE_RGB(24, 46, 74),
      UMATE_RGB(234, 234, 238), UMATE_RGB(214, 214, 220), UMATE_RGB(36, 36, 40),
      UMATE_RGB(53, 132, 228), UMATE_RGB(53, 132, 228), UMATE_RGB(184, 184, 192),
      UMATE_RGB(255, 255, 255), UMATE_RGB(246, 245, 244), UMATE_RGB(36, 36, 40),
      UMATE_RGB(232, 232, 236), UMATE_RGB(186, 186, 192), UMATE_RGB(224, 224, 228),
      UMATE_RGB(53, 132, 228), UMATE_RGB(255, 255, 255), UMATE_RGB(110, 110, 118) },
    { "Breeze Dark",
      UMATE_RGB(22, 34, 52), UMATE_RGB(12, 20, 34),
      UMATE_RGB(28, 32, 40), UMATE_RGB(44, 50, 62), UMATE_RGB(232, 236, 244),
      UMATE_RGB(61, 174, 233), UMATE_RGB(42, 122, 198), UMATE_RGB(48, 54, 66),
      UMATE_RGB(244, 248, 255), UMATE_RGB(35, 38, 46), UMATE_RGB(234, 238, 246),
      UMATE_RGB(44, 49, 60), UMATE_RGB(72, 82, 100), UMATE_RGB(54, 62, 76),
      UMATE_RGB(42, 122, 198), UMATE_RGB(255, 255, 255), UMATE_RGB(142, 154, 172) },
    { "Dracula",
      UMATE_RGB(38, 40, 58), UMATE_RGB(24, 26, 38),
      UMATE_RGB(34, 36, 48), UMATE_RGB(56, 58, 78), UMATE_RGB(248, 248, 242),
      UMATE_RGB(189, 147, 249), UMATE_RGB(98, 114, 164), UMATE_RGB(54, 56, 74),
      UMATE_RGB(248, 248, 242), UMATE_RGB(40, 42, 54), UMATE_RGB(248, 248, 242),
      UMATE_RGB(52, 55, 70), UMATE_RGB(84, 88, 112), UMATE_RGB(68, 71, 90),
      UMATE_RGB(189, 147, 249), UMATE_RGB(40, 42, 54), UMATE_RGB(152, 162, 196) },
    { "Nordic",
      UMATE_RGB(46, 52, 64), UMATE_RGB(32, 38, 48),
      UMATE_RGB(40, 46, 56), UMATE_RGB(59, 66, 82), UMATE_RGB(236, 239, 244),
      UMATE_RGB(136, 192, 208), UMATE_RGB(94, 129, 172), UMATE_RGB(59, 66, 82),
      UMATE_RGB(236, 239, 244), UMATE_RGB(46, 52, 64), UMATE_RGB(236, 239, 244),
      UMATE_RGB(59, 66, 82), UMATE_RGB(76, 86, 106), UMATE_RGB(67, 76, 94),
      UMATE_RGB(94, 129, 172), UMATE_RGB(236, 239, 244), UMATE_RGB(164, 174, 190) }
};

static const char *const wall_names[UMATE_WALL_COUNT] = {
    "MATE Green Waves",
    "True Unix Slate",
    "Aurora Geometric",
    "Classic Solid"
};

static int cur_theme;
static int cur_wall;

int umate_theme_count(void) { return UMATE_THEME_COUNT; }
int umate_theme_index(void) { return cur_theme; }

void umate_theme_set(int index)
{
    if (index >= 0 && index < UMATE_THEME_COUNT)
        cur_theme = index;
}

const char *umate_theme_name_at(int index)
{
    if (index < 0 || index >= UMATE_THEME_COUNT)
        index = 0;
    return themes[index].name;
}

const umate_theme *umate_theme_current(void)
{
    return &themes[cur_theme];
}

int umate_wall_count(void) { return UMATE_WALL_COUNT; }
int umate_wall_index(void) { return cur_wall; }

void umate_wall_set(int index)
{
    if (index >= 0 && index < UMATE_WALL_COUNT)
        cur_wall = index;
}

const char *umate_wall_name_at(int index)
{
    if (index < 0 || index >= UMATE_WALL_COUNT)
        index = 0;
    return wall_names[index];
}

void umate_config_defaults(umate_config *cfg)
{
    if (cfg == NULL)
        return;
    cfg->theme_index = 0;
    cfg->wall_index = 0;
    cfg->workspaces = 4;
}

void umate_config_parse(const char *text, umate_config *cfg)
{
    char line[128];
    const char *p = text;

    if (cfg == NULL)
        return;
    umate_config_defaults(cfg);
    if (text == NULL)
        return;
    while (*p != '\0') {
        size_t n = 0U;
        char *eq;
        int i;

        while (*p != '\0' && *p != '\n' && n + 1U < sizeof(line))
            line[n++] = *p++;
        while (*p != '\0' && *p != '\n')
            p++;
        if (*p == '\n')
            p++;
        line[n] = '\0';
        eq = strchr(line, '=');
        if (eq == NULL)
            continue;
        *eq = '\0';
        if (strcmp(line, "theme") == 0) {
            for (i = 0; i < UMATE_THEME_COUNT; i++) {
                if (strcmp(eq + 1, themes[i].name) == 0)
                    cfg->theme_index = i;
            }
        } else if (strcmp(line, "wallpaper") == 0) {
            for (i = 0; i < UMATE_WALL_COUNT; i++) {
                if (strcmp(eq + 1, wall_names[i]) == 0)
                    cfg->wall_index = i;
            }
        } else if (strcmp(line, "workspaces") == 0) {
            int ws = atoi(eq + 1);
            if (ws >= 1 && ws <= 4)
                cfg->workspaces = ws;
        }
    }
}

int umate_config_serialize(const umate_config *cfg, char *buf, int cap)
{
    if (cfg == NULL || buf == NULL || cap <= 0)
        return -1;
    return snprintf(buf, (size_t)cap,
                    "theme=%s\nwallpaper=%s\nworkspaces=%d\n",
                    umate_theme_name_at(cfg->theme_index),
                    umate_wall_name_at(cfg->wall_index),
                    cfg->workspaces);
}
