/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <string.h>

#include "mw/mw_tar.h"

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
    unsigned char buf[4096];
    mw_tar_entry entries[8];
    const unsigned char hello[] = "hello reunix tar\n";
    int used = 0;
    int count;

    used = mw_tar_append(buf, sizeof(buf), (size_t)used, "docs/", 0755, true, NULL, 0);
    check("append dir", used == 512);

    used = mw_tar_append(buf, sizeof(buf), (size_t)used, "docs/readme.txt", 0644,
                         false, hello, sizeof(hello) - 1);
    check("append file", used == 1536);

    used = mw_tar_finish(buf, sizeof(buf), (size_t)used);
    check("finish tar", used == 2560);

    count = mw_tar_parse(buf, (size_t)used, entries, 8);
    check("parse count == 2", count == 2);
    check("entry 0 is dir", entries[0].is_dir && strcmp(entries[0].name, "docs/") == 0);
    check("entry 1 is file", !entries[1].is_dir &&
                             strcmp(entries[1].name, "docs/readme.txt") == 0);
    check("entry 1 size", entries[1].size == sizeof(hello) - 1);
    check("entry 1 payload",
          memcmp(buf + entries[1].data_offset, hello, entries[1].size) == 0);

    buf[10] ^= 0xffU;
    check("corrupt checksum rejected", mw_tar_parse(buf, (size_t)used, entries, 8) == -1);

    return failures == 0 ? 0 : 1;
}
