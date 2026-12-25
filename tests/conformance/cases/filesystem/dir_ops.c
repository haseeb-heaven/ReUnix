/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>

int main(void)
{
    DIR *d;
    struct dirent *de;
    int saw_a = 0;
    int fd;

    mkdir("/tmp/cfdir", 0755);
    unlink("/tmp/cfdir/a.txt");
    fd = open("/tmp/cfdir/a.txt", O_CREAT | O_RDWR, 0644);
    if (fd >= 0)
        close(fd);
    CONF_CHECK(chdir("/tmp/cfdir") == 0, "chdir into directory");
    d = opendir(".");
    CONF_CHECK(d != NULL, "opendir .");
    if (d != NULL) {
        while ((de = readdir(d)) != NULL) {
            if (strcmp(de->d_name, "a.txt") == 0)
                saw_a = 1;
        }
        CONF_CHECK(closedir(d) == 0, "closedir");
    }
    CONF_CHECK(saw_a, "readdir saw a.txt");
    CONF_CHECK(chdir("/") == 0, "chdir back to /");
    struct stat st;
    CONF_CHECK(stat("/tmp/cfdir", &st) == 0 && S_ISDIR(st.st_mode),
               "stat directory S_ISDIR");
    unlink("/tmp/cfdir/a.txt");
    return conf_finish();
}
