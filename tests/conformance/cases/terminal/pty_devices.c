/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>

int main(void)
{
    int m;
    int s;
    char c = 0;
    ssize_t n;

    m = open("/dev/ptym0", O_RDWR, 0);
    s = open("/dev/ptys0", O_RDWR, 0);
    CONF_CHECK(m >= 0, "open /dev/ptym0 master");
    CONF_CHECK(s >= 0, "open /dev/ptys0 slave");
    if (m >= 0 && s >= 0) {
        n = write(m, "p", 1);
        CONF_CHECK(n == 1, "write to pty master");
        n = read(s, &c, 1);
        CONF_CHECK(n == 1 && c == 'p', "read from pty slave");
    }
    if (m >= 0)
        close(m);
    if (s >= 0)
        close(s);
    return conf_finish();
}
