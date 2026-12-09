/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "umate/umate_theme.h"

int main(void)
{
    umate_config cfg;
    umate_config parsed;
    char buf[256];

    assert(umate_theme_count() == 8);
    assert(umate_wall_count() == 4);
    umate_theme_set(6);
    assert(strcmp(umate_theme_current()->name, "Dracula") == 0);

    umate_config_defaults(&cfg);
    cfg.theme_index = 6;
    cfg.wall_index = 2;
    cfg.workspaces = 3;
    assert(umate_config_serialize(&cfg, buf, (int)sizeof(buf)) > 0);
    umate_config_parse(buf, &parsed);
    assert(parsed.theme_index == 6);
    assert(parsed.wall_index == 2);
    assert(parsed.workspaces == 3);

    umate_config_parse("theme=Bogus\nworkspaces=99\n", &parsed);
    assert(parsed.theme_index == 0);
    assert(parsed.workspaces == 4);

    printf("umate-theme tests passed\n");
    return 0;
}
