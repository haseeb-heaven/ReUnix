/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 termcap implementation inspired by Research Unix V10
 * libtermlib. Reads /etc/termcap, or an entry/path from $TERMCAP. */

#include "termlib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TB_CAPACITY 8192
#define TB_LINE 512

static char tb_entry[TB_CAPACITY];
static char tb_strings[TB_CAPACITY];
static char *tb_string_top = tb_strings;

static int tb_name_matches(const char *line, const char *name)
{
    const char *cursor = line;
    size_t name_len = strlen(name);

    while (*cursor != '\0' && *cursor != ':' && *cursor != '\n') {
        const char *end = cursor;
        while (*end != '\0' && *end != '|' && *end != ':' && *end != '\n') {
            end++;
        }
        if ((size_t)(end - cursor) == name_len && strncmp(cursor, name, name_len) == 0) {
            return 1;
        }
        if (*end != '|') {
            break;
        }
        cursor = end + 1;
    }
    return 0;
}

static int tb_load_file(const char *path, const char *name)
{
    FILE *fp = fopen(path, "r");
    char line[TB_LINE];
    size_t used = 0;
    int collecting = 0;

    if (fp == NULL) {
        return 0;
    }
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        size_t len = strlen(line);
        int continued;

        if (!collecting) {
            if (line[0] == '#' || line[0] == '\n') {
                continue;
            }
            if (!tb_name_matches(line, name)) {
                continue;
            }
            collecting = 1;
            used = 0;
        }
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        continued = len > 0 && line[len - 1] == '\\';
        if (continued) {
            len--;
        }
        if (used + len + 1 >= sizeof(tb_entry)) {
            fclose(fp);
            return 0;
        }
        memcpy(tb_entry + used, line, len);
        used += len;
        tb_entry[used] = '\0';
        if (!continued) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return collecting && tb_entry[0] != '\0';
}

int tgetent(char *bp, const char *name)
{
    const char *termcap = getenv("TERMCAP");

    (void)bp;
    tb_entry[0] = '\0';
    tb_string_top = tb_strings;
    if (name == NULL || name[0] == '\0') {
        return 0;
    }
    if (termcap != NULL && termcap[0] != '\0' && termcap[0] != '/') {
        size_t len = strlen(termcap);
        if (len >= sizeof(tb_entry)) {
            return 0;
        }
        memcpy(tb_entry, termcap, len + 1);
        return 1;
    }
    if (tb_load_file(termcap != NULL && termcap[0] == '/' ? termcap : "/etc/termcap", name)) {
        return 1;
    }
    return 0;
}

static const char *tb_field(void)
{
    const char *colon = strchr(tb_entry, ':');

    return colon != NULL ? colon + 1 : tb_entry + strlen(tb_entry);
}

static const char *tb_find(const char *id)
{
    const char *cursor = tb_field();

    while (cursor != NULL && *cursor != '\0') {
        const char *end = strchr(cursor, ':');
        size_t len = end != NULL ? (size_t)(end - cursor) : strlen(cursor);

        if (len >= 2 && cursor[0] == id[0] && cursor[1] == id[1]) {
            return cursor + 2;
        }
        cursor = end != NULL ? end + 1 : NULL;
    }
    return NULL;
}

int tgetflag(const char *id)
{
    const char *field = tb_find(id);

    return field != NULL && (*field == ':' || *field == '\0');
}

int tgetnum(const char *id)
{
    const char *field = tb_find(id);

    return (field != NULL && *field == '#') ? atoi(field + 1) : -1;
}

static char *tb_decode(const char *src, char *dst)
{
    while (*src != '\0' && *src != ':') {
        if (*src != '\\') {
            *dst++ = *src++;
            continue;
        }
        src++;
        switch (*src) {
        case 'E':
        case 'e':
            *dst++ = '\033';
            src++;
            break;
        case 'n':
            *dst++ = '\n';
            src++;
            break;
        case 'r':
            *dst++ = '\r';
            src++;
            break;
        case 't':
            *dst++ = '\t';
            src++;
            break;
        case 'b':
            *dst++ = '\b';
            src++;
            break;
        case 'f':
            *dst++ = '\f';
            src++;
            break;
        case 's':
            *dst++ = ' ';
            src++;
            break;
        case '^':
            src++;
            if (*src != '\0') {
                *dst++ = (char)(*src == '?' ? 0177 : (*src & 037));
                src++;
            }
            break;
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7': {
            int value = 0;
            int digits = 0;
            while (digits < 3 && *src >= '0' && *src <= '7') {
                value = value * 8 + (*src++ - '0');
                digits++;
            }
            if (value != 0) {
                *dst++ = (char)value;
            }
            break;
        }
        case '\0':
            break;
        default:
            *dst++ = *src++;
            break;
        }
    }
    *dst = '\0';
    return dst;
}

char *tgetstr(const char *id, char **area)
{
    const char *field = tb_find(id);
    char *dst;

    if (field == NULL || *field != '=') {
        return NULL;
    }
    if (area != NULL && *area != NULL) {
        dst = *area;
    } else {
        dst = tb_string_top;
    }
    tb_decode(field + 1, dst);
    if (area != NULL) {
        *area = dst + strlen(dst) + 1;
    } else {
        tb_string_top = dst + strlen(dst) + 1;
    }
    return dst;
}

static char *tb_putnum(char *out, int value, int width)
{
    char digits[12];
    int count = 0;

    if (value < 0) {
        value = 0;
    }
    do {
        digits[count++] = (char)('0' + value % 10);
        value /= 10;
    } while (value > 0 && count < (int)sizeof(digits));
    while (count < width) {
        digits[count++] = '0';
    }
    while (count > 0) {
        *out++ = digits[--count];
    }
    return out;
}

char *tgoto(const char *cap, int col, int row)
{
    static char result[64];
    char *out = result;
    int px = col;
    int py = row;
    int flip = 0;

    if (cap == NULL) {
        cap = "";
    }
    while (*cap != '\0' && out < result + sizeof(result) - 1) {
        if (*cap != '%') {
            *out++ = *cap++;
            continue;
        }
        cap++;
        switch (*cap) {
        case '%':
            *out++ = '%';
            cap++;
            break;
        case 'd':
            out = tb_putnum(out, flip ? px : py, 0);
            flip = !flip;
            cap++;
            break;
        case '2':
            out = tb_putnum(out, flip ? px : py, 2);
            flip = !flip;
            cap++;
            break;
        case '3':
            out = tb_putnum(out, flip ? px : py, 3);
            flip = !flip;
            cap++;
            break;
        case '.':
            *out++ = (char)px;
            cap++;
            break;
        case '+':
            cap++;
            *out++ = (char)((flip ? px : py) + *cap);
            flip = !flip;
            if (*cap != '\0') {
                cap++;
            }
            break;
        case 'r': {
            int swap = px;
            px = py;
            py = swap;
            cap++;
            break;
        }
        case 'i':
            px++;
            py++;
            cap++;
            break;
        case 'n':
            px ^= 0140;
            py ^= 0140;
            cap++;
            break;
        case 'B': {
            int value = flip ? px : py;
            out = tb_putnum(out, ((value / 10) << 4) + (value % 10), 0);
            flip = !flip;
            cap++;
            break;
        }
        case 'D':
            py -= 2 * px;
            cap++;
            break;
        default:
            *out++ = *cap++;
            break;
        }
    }
    *out = '\0';
    return result;
}

/* Padding sequences ($<...>) are stripped: ReUnix terminals do not need the
 * historical delay characters, and emitting fake ones would corrupt output. */
int tputs(const char *cp, int affcnt, int (*outc)(int))
{
    (void)affcnt;
    if (cp == NULL || outc == NULL) {
        return 0;
    }
    /* V7 termcap encodes padding as a leading decimal count. */
    while (*cp >= '0' && *cp <= '9') {
        cp++;
    }
    if (*cp == '.') {
        cp++;
        while (*cp >= '0' && *cp <= '9') {
            cp++;
        }
    }
    while (*cp != '\0') {
        if (cp[0] == '$' && cp[1] == '<') {
            cp += 2;
            while (*cp != '\0' && *cp != '>') {
                cp++;
            }
            if (*cp == '>') {
                cp++;
            }
            continue;
        }
        outc((unsigned char)*cp++);
    }
    return 0;
}
