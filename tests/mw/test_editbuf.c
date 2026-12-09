/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>

#include "mw/mw_editbuf.h"

static int failures;

static void check(const char *label, int cond)
{
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", label);
        failures++;
    }
}

int main(void)
{
    char storage[16];
    mw_editbuf eb;

    mw_editbuf_init(&eb, storage, 8);
    check("init empty", eb.length == 0 && eb.cursor == 0 && !eb.dirty);

    check("insert a", mw_editbuf_insert(&eb, 'a'));
    check("insert b", mw_editbuf_insert(&eb, 'b'));
    check("insert newline", mw_editbuf_insert(&eb, '\n'));
    check("insert c", mw_editbuf_insert(&eb, 'c'));
    check("content ab\\nc", strcmp(storage, "ab\nc") == 0);
    check("line count == 2", mw_editbuf_line_count(&eb) == 2);

    check("move left", mw_editbuf_move_left(&eb));
    check("insert X mid-buffer", mw_editbuf_insert(&eb, 'X'));
    check("content ab\\nXc", strcmp(storage, "ab\nXc") == 0);

    check("backspace removes X", mw_editbuf_backspace(&eb));
    check("content ab\\nc after bs", strcmp(storage, "ab\nc") == 0);

    mw_editbuf_reset(&eb);
    check("reset clears buffer", eb.length == 0 && eb.cursor == 0 && !eb.dirty);

    return failures == 0 ? 0 : 1;
}
