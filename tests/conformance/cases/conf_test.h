/* ReUnix project code; not part of original AT&T Unix. */
#ifndef REUNIX_CONFORMANCE_TEST_H
#define REUNIX_CONFORMANCE_TEST_H

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

static int conf_failures = 0;

#define CONF_CHECK(cond, msg) do { \
    if (!(cond)) { \
        printf("FAIL %s (errno=%d)\n", msg, errno); \
        conf_failures++; \
    } else { \
        printf("ok   %s\n", msg); \
    } \
} while (0)

static int conf_finish(void)
{
    if (conf_failures == 0) {
        printf("RESULT PASS\n");
        return 0;
    }
    printf("RESULT FAIL %d check(s)\n", conf_failures);
    return 1;
}

#endif
