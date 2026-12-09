/* ReUnix project code; not part of original Research Unix V7.
 *
 * Pure-C11 text editor buffer operations shared between UEditor and host
 * CTest unit tests.
 */

#include <string.h>

#include "mw/mw_editbuf.h"

void mw_editbuf_init(mw_editbuf *eb, char *storage, int capacity)
{
    if (eb == NULL || storage == NULL || capacity <= 0)
        return;
    eb->data = storage;
    eb->capacity = capacity;
    eb->length = 0;
    eb->cursor = 0;
    eb->dirty = false;
    eb->data[0] = '\0';
}

void mw_editbuf_reset(mw_editbuf *eb)
{
    if (eb == NULL || eb->data == NULL)
        return;
    eb->length = 0;
    eb->cursor = 0;
    eb->dirty = false;
    eb->data[0] = '\0';
}

bool mw_editbuf_insert(mw_editbuf *eb, char ch)
{
    if (eb == NULL || eb->data == NULL || eb->length >= eb->capacity)
        return false;
    if (eb->cursor < 0)
        eb->cursor = 0;
    if (eb->cursor > eb->length)
        eb->cursor = eb->length;
    memmove(eb->data + eb->cursor + 1, eb->data + eb->cursor,
            (size_t)(eb->length - eb->cursor));
    eb->data[eb->cursor++] = ch;
    eb->length++;
    eb->data[eb->length] = '\0';
    eb->dirty = true;
    return true;
}

bool mw_editbuf_backspace(mw_editbuf *eb)
{
    if (eb == NULL || eb->data == NULL || eb->cursor <= 0 || eb->length <= 0)
        return false;
    memmove(eb->data + eb->cursor - 1, eb->data + eb->cursor,
            (size_t)(eb->length - eb->cursor));
    eb->cursor--;
    eb->length--;
    eb->data[eb->length] = '\0';
    eb->dirty = true;
    return true;
}

bool mw_editbuf_move_left(mw_editbuf *eb)
{
    if (eb == NULL || eb->cursor <= 0)
        return false;
    eb->cursor--;
    return true;
}

bool mw_editbuf_move_right(mw_editbuf *eb)
{
    if (eb == NULL || eb->cursor >= eb->length)
        return false;
    eb->cursor++;
    return true;
}

int mw_editbuf_line_count(const mw_editbuf *eb)
{
    int lines = 1;
    int i;

    if (eb == NULL || eb->data == NULL)
        return 0;
    for (i = 0; i < eb->length; i++) {
        if (eb->data[i] == '\n')
            lines++;
    }
    return lines;
}
