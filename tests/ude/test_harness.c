/* ReUnix project code; not part of original Research Unix V7. */

#include "test_harness.h"

#define _XOPEN_SOURCE 700
#define _DARWIN_C_SOURCE 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ude/ude_platform.h"

int ude_test_failure_count = 0;

static char ude_test_etc_root[160];

void ude_test_reset_accounts(void)
{
    char template[] = "/tmp/reunix-ude-auth-XXXXXX";
    char *created = mkdtemp(template);

    memset(ude_test_etc_root, 0, sizeof(ude_test_etc_root));
    if (created != NULL) {
        snprintf(ude_test_etc_root, sizeof(ude_test_etc_root), "%s", created);
        setenv("REUNIX_ETC", ude_test_etc_root, 1);
    }
}

int ude_test_add_account(const char *username, const char *password, int is_admin)
{
    return ude_platform_create_account(username, password, is_admin != 0) ? 1 : 0;
}

void ude_test_record_failure(const char *file, int line, const char *expression)
{
    printf( "%s:%d: check failed: %s\n", file, line, expression);
    ude_test_failure_count++;
}

int ude_test_finish(const char *suite_name)
{
    if (ude_test_failure_count == 0) {
        printf("PASS %s\n", suite_name);
        return 0;
    }

    printf( "FAIL %s (%d checks failed)\n", suite_name, ude_test_failure_count);
    return 1;
}
