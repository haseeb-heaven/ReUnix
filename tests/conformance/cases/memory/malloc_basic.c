/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <stdlib.h>

int main(void)
{
    unsigned char *a;
    unsigned char *b;
    int i;
    int ok = 1;

    a = (unsigned char *)malloc(1024);
    b = (unsigned char *)calloc(128, 8);
    CONF_CHECK(a != NULL, "malloc");
    CONF_CHECK(b != NULL, "calloc");
    if (a == NULL || b == NULL)
        return conf_finish();
    for (i = 0; i < 1024; i++)
        a[i] = (unsigned char)(i & 0xff);
    for (i = 0; i < 1024; i++)
        if (b[i] != 0)
            ok = 0;
    CONF_CHECK(ok, "calloc zero-initialised");
    a = (unsigned char *)realloc(a, 4096);
    CONF_CHECK(a != NULL, "realloc");
    if (a != NULL) {
        ok = 1;
        for (i = 0; i < 1024; i++)
            if (a[i] != (unsigned char)(i & 0xff))
                ok = 0;
        CONF_CHECK(ok, "realloc preserves contents");
        free(a);
    }
    free(b);
    return conf_finish();
}
