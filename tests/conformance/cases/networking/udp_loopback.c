/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int main(void)
{
    int s;
    struct sockaddr_in addr;
    char buf[8];
    ssize_t n;

    s = socket(AF_INET, SOCK_DGRAM, 0);
    CONF_CHECK(s >= 0, "AF_INET SOCK_DGRAM socket");
    if (s < 0)
        return conf_finish();
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(4322);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    CONF_CHECK(bind(s, (struct sockaddr *)&addr, sizeof(addr)) == 0, "bind UDP loopback");
    CONF_CHECK(sendto(s, "U", 1, 0, (struct sockaddr *)&addr, sizeof(addr)) == 1,
               "sendto loopback");
    memset(buf, 0, sizeof(buf));
    n = recvfrom(s, buf, sizeof(buf), 0, NULL, NULL);
    CONF_CHECK(n == 1 && buf[0] == 'U', "recvfrom loopback");
    close(s);
    return conf_finish();
}
