/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>
#include <sys/stat.h>

int main(void)
{
    struct stat st1;
    struct stat st2;
    int fd;

    unlink("/tmp/conf_stat");
    fd = open("/tmp/conf_stat", O_CREAT | O_RDWR, 0644);
    CONF_CHECK(fd >= 0, "open temp file");
    if (fd < 0)
        return conf_finish();
    write(fd, "twelve bytes", 12);
    CONF_CHECK(fstat(fd, &st1) == 0, "fstat");
    CONF_CHECK(S_ISREG(st1.st_mode), "S_ISREG on fstat");
    CONF_CHECK(st1.st_size == 12, "fstat size 12");
    CONF_CHECK(st1.st_nlink == 1, "fstat nlink 1");
    CONF_CHECK(stat("/tmp/conf_stat", &st2) == 0, "stat");
    CONF_CHECK(S_ISREG(st2.st_mode), "S_ISREG on stat");
    CONF_CHECK(st2.st_size == 12, "stat size 12");
    CONF_CHECK(st2.st_ino == st1.st_ino, "stat/fstat inode match");
    CONF_CHECK(st2.st_uid == getuid(), "stat uid matches getuid");
    close(fd);
    unlink("/tmp/conf_stat");

    errno = 0;
    CONF_CHECK(stat("/tmp/cf_nofile", &st2) == -1 && errno == ENOENT,
               "stat missing -> ENOENT");
    errno = 0;
    CONF_CHECK(fstat(99, &st2) == -1 && errno == EBADF, "fstat bad fd -> EBADF");
    return conf_finish();
}
