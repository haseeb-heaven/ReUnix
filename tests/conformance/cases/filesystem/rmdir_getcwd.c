/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/stat.h>

int main(void)
{
    char cwd[128];

    mkdir("/tmp/cf_rmdir", 0755);
    CONF_CHECK(chdir("/tmp/cf_rmdir") == 0, "chdir into empty dir");
    CONF_CHECK(getcwd(cwd, sizeof(cwd)) != NULL && strcmp(cwd, "/tmp/cf_rmdir") == 0,
               "getcwd returns absolute path");
    CONF_CHECK(chdir("/") == 0, "chdir back to /");
    CONF_CHECK(rmdir("/tmp/cf_rmdir") == 0, "rmdir empty directory");
    errno = 0;
    CONF_CHECK(access("/tmp/cf_rmdir", F_OK) == -1 && errno == ENOENT,
               "rmdir removed directory");
    return conf_finish();
}
