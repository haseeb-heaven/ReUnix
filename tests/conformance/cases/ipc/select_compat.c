/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/select.h>
#include <sys/time.h>

int main(void)
{
    fd_set set;
    struct timeval tv;

    FD_ZERO(&set);
    FD_SET(0, &set);
    tv.tv_sec = 0;
    tv.tv_usec = 0;
    CONF_CHECK(select(1, &set, NULL, NULL, &tv) >= 0, "select");
    return conf_finish();
}
