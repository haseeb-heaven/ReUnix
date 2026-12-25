/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>
#include <sys/stat.h>

int main(void)
{
    struct stat st1;
    struct stat st2;
    int fd;

    unlink("/tmp/cf_ha");
    unlink("/tmp/cf_hb");
    fd = open("/tmp/cf_ha", O_CREAT | O_RDWR, 0644);
    if (fd >= 0) {
        write(fd, "x", 1);
        close(fd);
    }
    CONF_CHECK(link("/tmp/cf_ha", "/tmp/cf_hb") == 0, "link creates hard link");
    CONF_CHECK(stat("/tmp/cf_ha", &st1) == 0, "stat original");
    CONF_CHECK(stat("/tmp/cf_hb", &st2) == 0, "stat link");
    CONF_CHECK(st1.st_ino == st2.st_ino, "link shares inode");
    CONF_CHECK(st1.st_nlink == 2, "nlink is 2");
    unlink("/tmp/cf_ha");
    unlink("/tmp/cf_hb");
    return conf_finish();
}
