/* ReUnix project code; not part of original Research Unix V7. */

#ifndef UDE_TEST_HARNESS_H
#define UDE_TEST_HARNESS_H

#include <stdio.h>

extern int ude_test_failure_count;

void ude_test_record_failure(const char *file, int line, const char *expression);
int ude_test_finish(const char *suite_name);

void ude_test_reset_accounts(void);
int ude_test_add_account(const char *username, const char *password, int is_admin);

#define UDE_CHECK(expression)                                                                    \
    do {                                                                                         \
        if (!(expression))                                                                       \
            ude_test_record_failure(__FILE__, __LINE__, #expression);                            \
    } while (0)

#define UDE_CHECK_EQUAL_INT(expected, actual)                                                    \
    do {                                                                                         \
        long ude_expected_value = (long)(expected);                                              \
        long ude_actual_value = (long)(actual);                                                   \
        if (ude_expected_value != ude_actual_value) {                                            \
            fprintf(stderr, "%s:%d: expected %ld, got %ld\n", __FILE__, __LINE__,                \
                    ude_expected_value, ude_actual_value);                                       \
            ude_test_record_failure(__FILE__, __LINE__, #actual);                                \
        }                                                                                        \
    } while (0)

#endif
