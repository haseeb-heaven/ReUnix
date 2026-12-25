/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>

int main(void)
{
    int fd;

    unlink("/tmp/conf_access");
    fd = open("/tmp/conf_access", O_CREAT | O_RDWR, 0644);
    if (fd >= 0)
        close(fd);
    CONF_CHECK(access("/tmp/conf_access", F_OK) == 0, "access F_OK");
    CONF_CHECK(access("/tmp/conf_access", R_OK | W_OK) == 0, "access R_OK|W_OK");
    errno = 0;
    CONF_CHECK(access("/tmp/conf_absent_xyz", F_OK) == -1 && errno == ENOENT,
               "access missing -> ENOENT");
    unlink("/tmp/conf_access");
    return conf_finish();
}
