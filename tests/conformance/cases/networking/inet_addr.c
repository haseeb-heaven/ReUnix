/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <arpa/inet.h>

int main(void)
{
    in_addr_t a = inet_addr("127.0.0.1");
    CONF_CHECK(a == htonl(INADDR_LOOPBACK), "inet_addr 127.0.0.1");
    CONF_CHECK(inet_addr("999.1.1.1") == (in_addr_t)-1, "inet_addr rejects invalid");
    return conf_finish();
}
