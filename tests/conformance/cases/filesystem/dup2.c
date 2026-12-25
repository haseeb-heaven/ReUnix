/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>

int main(void)
{
    int fd;
    char buf[8];

    unlink("/tmp/cf_dup");
    fd = open("/tmp/cf_dup", O_CREAT | O_RDWR, 0644);
    CONF_CHECK(fd >= 0, "open file");
    if (fd < 0)
        return conf_finish();
    CONF_CHECK(dup2(fd, 9) == 9, "dup2 to fd 9");
    close(fd);
    CONF_CHECK(write(9, "dup", 3) == 3, "write via duplicated fd");
    close(9);
    fd = open("/tmp/cf_dup", O_RDONLY, 0);
    memset(buf, 0, sizeof(buf));
    CONF_CHECK(read(fd, buf, 3) == 3 && strcmp(buf, "dup") == 0,
               "read back via pathname");
    close(fd);
    unlink("/tmp/cf_dup");
    return conf_finish();
}
