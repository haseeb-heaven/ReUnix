/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

int main(void)
{
    struct addrinfo hints;
    struct addrinfo *res = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    CONF_CHECK(getaddrinfo("127.0.0.1", "80", &hints, &res) == 0, "getaddrinfo");
    if (res != NULL)
        freeaddrinfo(res);
    return conf_finish();
}
