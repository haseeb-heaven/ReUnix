/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>
#include <sys/stat.h>

int main(void)
{
    struct flock fl;
    int fd;

    unlink("/tmp/cf_lock");
    fd = open("/tmp/cf_lock", O_CREAT | O_RDWR, 0644);
    CONF_CHECK(fd >= 0, "open file");
    if (fd < 0)
        return conf_finish();
    memset(&fl, 0, sizeof(fl));
    fl.l_type = F_WRLCK;
    fl.l_whence = SEEK_SET;
    CONF_CHECK(fcntl(fd, F_SETLK, &fl) == 0, "fcntl F_SETLK write lock");
    close(fd);
    unlink("/tmp/cf_lock");
    return conf_finish();
}
