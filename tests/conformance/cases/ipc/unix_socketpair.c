/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/socket.h>
#include <poll.h>

int main(void)
{
    int sv[2];
    char c = 0;
    struct ucred cred;
    socklen_t len = sizeof(cred);
    ssize_t n;

    CONF_CHECK(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0, "socketpair AF_UNIX");
    CONF_CHECK(write(sv[0], "Q", 1) == 1, "write socketpair");
    n = read(sv[1], &c, 1);
    CONF_CHECK(n == 1 && c == 'Q', "read socketpair");
    CONF_CHECK(send(sv[0], "R", 1, 0) == 1, "send");
    n = recv(sv[1], &c, 1, 0);
    CONF_CHECK(n == 1 && c == 'R', "recv");
    CONF_CHECK(getsockopt(sv[0], SOL_SOCKET, SO_PEERCRED, &cred, &len) == 0,
               "SO_PEERCRED");
    CONF_CHECK(cred.pid == getpid(), "SO_PEERCRED pid matches");
    CONF_CHECK(shutdown(sv[0], SHUT_RDWR) == 0, "shutdown");
    close(sv[0]);
    close(sv[1]);
    return conf_finish();
}
