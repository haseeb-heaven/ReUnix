/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/stat.h>

int main(void)
{
    char buf[64];
    ssize_t n;
    struct stat st;

    unlink("/tmp/cf_sym");
    CONF_CHECK(symlink("/bin/sh", "/tmp/cf_sym") == 0, "symlink");
    n = readlink("/tmp/cf_sym", buf, sizeof(buf) - 1);
    CONF_CHECK(n > 0, "readlink returns target length");
    if (n > 0) {
        buf[n] = 0;
        CONF_CHECK(strcmp(buf, "/bin/sh") == 0, "readlink target matches");
    }
    CONF_CHECK(lstat("/tmp/cf_sym", &st) == 0, "lstat");
    unlink("/tmp/cf_sym");
    return conf_finish();
}
