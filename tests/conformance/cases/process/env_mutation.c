/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <stdlib.h>

int main(void)
{
    CONF_CHECK(setenv("CONF_VAR", "1", 1) == 0, "setenv");
    CONF_CHECK(strcmp(getenv("CONF_VAR"), "1") == 0, "getenv sees setenv");
    CONF_CHECK(unsetenv("CONF_VAR") == 0, "unsetenv");
    return conf_finish();
}
