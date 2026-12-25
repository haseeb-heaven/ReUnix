/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>
#include <sys/stat.h>

int main(void)
{
    int fd;

    mkdir("/tmp/cfpath", 0755);
    fd = open("/tmp/cfpath/p1", O_CREAT | O_RDWR, 0644);
    if (fd >= 0)
        close(fd);
    CONF_CHECK(access("/tmp/cfpath/./p1", F_OK) == 0, "path with /./ resolves");
    CONF_CHECK(access("/tmp/cfpath/../confpath/p1", F_OK) == 0,
               "path with /../ resolves");
    CONF_CHECK(chdir("/tmp/cfpath") == 0, "chdir relative setup");
    CONF_CHECK(access("p1", F_OK) == 0, "relative path resolves");
    errno = 0;
    CONF_CHECK(access("no_such_entry", F_OK) == -1 && errno == ENOENT,
               "missing relative path -> ENOENT");
    chdir("/");
    unlink("/tmp/cfpath/p1");
    return conf_finish();
}
