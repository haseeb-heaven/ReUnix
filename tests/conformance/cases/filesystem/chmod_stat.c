/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>
#include <sys/stat.h>

int main(void)
{
    struct stat st;
    int fd;

    unlink("/tmp/cf_mode");
    fd = open("/tmp/cf_mode", O_CREAT | O_RDWR, 0600);
    CONF_CHECK(fd >= 0, "create 0600 file");
    close(fd);
    CONF_CHECK(chmod("/tmp/cf_mode", 0755) == 0, "chmod 0755");
    CONF_CHECK(stat("/tmp/cf_mode", &st) == 0, "stat after chmod");
    CONF_CHECK((st.st_mode & 07777) == 0755, "mode is 0755");
    CONF_CHECK(chmod("/tmp/cf_mode", 0644) == 0, "chmod 0644");
    CONF_CHECK(stat("/tmp/cf_mode", &st) == 0 && (st.st_mode & 0777) == 0644,
               "mode is 0644");
    CONF_CHECK(access("/tmp/cf_mode", R_OK | W_OK) == 0, "access R_OK|W_OK");
    unlink("/tmp/cf_mode");
    return conf_finish();
}
