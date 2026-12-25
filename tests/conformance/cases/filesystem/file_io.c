/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>
#include <sys/stat.h>

int main(void)
{
    int fd;
    char buf[16];
    ssize_t n;

    unlink("/tmp/cf_file");
    fd = open("/tmp/cf_file", O_CREAT | O_RDWR, 0644);
    CONF_CHECK(fd >= 0, "open O_CREAT");
    if (fd < 0)
        return conf_finish();
    n = write(fd, "hello", 5);
    CONF_CHECK(n == 5, "write 5 bytes");
    CONF_CHECK(lseek(fd, 0, SEEK_SET) == 0, "lseek start");
    memset(buf, 0, sizeof(buf));
    n = read(fd, buf, 5);
    CONF_CHECK(n == 5 && strcmp(buf, "hello") == 0, "read back data");
    CONF_CHECK(lseek(fd, 0, SEEK_END) == 5, "lseek end");
    close(fd);

    errno = 0;
    fd = open("/tmp/cf_miss", O_RDONLY);
    CONF_CHECK(fd == -1 && errno == ENOENT, "open missing -> ENOENT");

    errno = 0;
    fd = open("/tmp/cf_file", O_CREAT | O_EXCL | O_RDWR, 0644);
    CONF_CHECK(fd == -1 && errno == EEXIST, "O_CREAT|O_EXCL existing -> EEXIST");

    fd = open("/tmp/cf_file", O_WRONLY | O_APPEND, 0644);
    CONF_CHECK(fd >= 0, "open O_APPEND");
    write(fd, "!", 1);
    close(fd);
    fd = open("/tmp/cf_file", O_RDONLY, 0);
    memset(buf, 0, sizeof(buf));
    n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    CONF_CHECK(n == 6 && strcmp(buf, "hello!") == 0, "O_APPEND appends at end");
    CONF_CHECK(unlink("/tmp/cf_file") == 0, "unlink file");
    errno = 0;
    CONF_CHECK(stat("/tmp/cf_file", (struct stat *)&buf) == -1 && errno == ENOENT,
               "stat after unlink -> ENOENT");
    return conf_finish();
}
