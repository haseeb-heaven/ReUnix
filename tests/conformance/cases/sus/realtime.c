/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <time.h>

int main(void)
{
    struct timespec ts;
    CONF_CHECK(clock_gettime(CLOCK_REALTIME, &ts) == 0, "clock_gettime");
    CONF_CHECK(ts.tv_sec > 0, "clock_gettime epoch");
    return conf_finish();
}
