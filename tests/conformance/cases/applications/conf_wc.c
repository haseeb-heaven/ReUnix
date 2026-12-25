/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <fcntl.h>
#include <ctype.h>
#include <stdlib.h>

static int count_words(const char *path)
{
    int fd = open(path, O_RDONLY, 0);
    char buf[64];
    int in_word = 0;
    int words = 0;
    ssize_t n;
    ssize_t i;

    if (fd < 0)
        return -1;
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        for (i = 0; i < n; i++) {
            if (isspace((unsigned char)buf[i])) {
                in_word = 0;
            } else if (!in_word) {
                in_word = 1;
                words++;
            }
        }
    }
    close(fd);
    return words;
}

int main(void)
{
    int fd;
    int fd2;

    unlink("/tmp/conf_wc_input");
    fd = open("/tmp/conf_wc_input", O_CREAT | O_RDWR, 0644);
    CONF_CHECK(fd >= 0, "create input file");
    if (fd < 0)
        return conf_finish();
    write(fd, "one two three\nfour five\n", 23);
    close(fd);
    CONF_CHECK(count_words("/tmp/conf_wc_input") == 5, "word count is 5");
    fd2 = open("/tmp/conf_wc_out", O_CREAT | O_WRONLY, 0644);
    if (fd2 >= 0)
        close(fd2);
    CONF_CHECK(rename("/tmp/conf_wc_out", "/tmp/cf_renamed") == 0, "rename");
    unlink("/tmp/conf_wc_input");
    unlink("/tmp/cf_renamed");
    return conf_finish();
}
