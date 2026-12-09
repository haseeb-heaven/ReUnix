/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_EDITBUF_H
#define MW_EDITBUF_H

#include <stdbool.h>

typedef struct mw_editbuf {
    char *data;
    int capacity;
    int length;
    int cursor;
    bool dirty;
} mw_editbuf;

void mw_editbuf_init(mw_editbuf *eb, char *storage, int capacity);
void mw_editbuf_reset(mw_editbuf *eb);
bool mw_editbuf_insert(mw_editbuf *eb, char ch);
bool mw_editbuf_backspace(mw_editbuf *eb);
bool mw_editbuf_move_left(mw_editbuf *eb);
bool mw_editbuf_move_right(mw_editbuf *eb);
int mw_editbuf_line_count(const mw_editbuf *eb);

#endif
