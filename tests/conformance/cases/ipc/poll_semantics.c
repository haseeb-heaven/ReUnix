/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <poll.h>

int main(void)
{
    int fds[2];
    struct pollfd p;
    char c = 0;

    CONF_CHECK(pipe(fds) == 0, "pipe");
    p.fd = fds[0];
    p.events = POLLIN;
    p.revents = 0;
    CONF_CHECK(poll(&p, 1, 0) == 0, "poll zero timeout with no data -> 0");
    write(fds[1], "p", 1);
    p.revents = 0;
    CONF_CHECK(poll(&p, 1, 100) == 1 && (p.revents & POLLIN) != 0,
               "poll reports POLLIN after write");
    read(fds[0], &c, 1);
    p.fd = fds[0];
    p.events = POLLIN;
    p.revents = 0;
    CONF_CHECK(poll(&p, 1, 20) == 0, "poll timeout with no data -> 0");
    close(fds[0]);
    close(fds[1]);
    return conf_finish();
}
