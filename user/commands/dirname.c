/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of dirname(1). */

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    char buf[512];
    size_t len;

    if (argc < 2) {
        fprintf(stderr, "usage: dirname string\n");
        return 1;
    }

    snprintf(buf, sizeof(buf), "%s", argv[1]);
    len = strlen(buf);
    if (len == 0) {
        puts(".");
        return 0;
    }

    while (len > 1U && buf[len - 1U] == '/') {
        buf[--len] = '\0';
    }
    if (len == 1U && buf[0] == '/') {
        puts("/");
        return 0;
    }

    while (len > 0U && buf[len - 1U] != '/') {
        len--;
    }
    if (len == 0U) {
        puts(".");
        return 0;
    }

    while (len > 1U && buf[len - 1U] == '/') {
        len--;
    }
    buf[len] = '\0';
    puts(buf);
    return 0;
}
