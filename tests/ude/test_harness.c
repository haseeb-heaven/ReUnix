/* ReUnix project code; not part of original Research Unix V7. */

#include "test_harness.h"

int ude_test_failure_count = 0;

void ude_test_record_failure(const char *file, int line, const char *expression)
{
    fprintf(stderr, "%s:%d: check failed: %s\n", file, line, expression);
    ude_test_failure_count++;
}

int ude_test_finish(const char *suite_name)
{
    if (ude_test_failure_count == 0) {
        printf("PASS %s\n", suite_name);
        return 0;
    }

    fprintf(stderr, "FAIL %s (%d checks failed)\n", suite_name, ude_test_failure_count);
    return 1;
}
