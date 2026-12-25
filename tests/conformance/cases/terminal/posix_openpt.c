/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <stdlib.h>
#include <fcntl.h>

int main(void)
{
    int m = posix_openpt(O_RDWR);
    CONF_CHECK(m >= 0, "posix_openpt");
    if (m >= 0) {
        CONF_CHECK(grantpt(m) == 0, "grantpt");
        CONF_CHECK(unlockpt(m) == 0, "unlockpt");
        CONF_CHECK(ptsname(m) != NULL, "ptsname");
        close(m);
    }
    return conf_finish();
}
