/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <termios.h>

int main(void)
{
    struct termios t;
    CONF_CHECK(tcgetattr(0, &t) == 0, "tcgetattr stdin");
    return conf_finish();
}
