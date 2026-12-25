/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/stat.h>

int main(void)
{
    struct stat st;

    unlink("/tmp/cf_fifo");
    CONF_CHECK(mkfifo("/tmp/cf_fifo", 0644) == 0, "mkfifo");
    CONF_CHECK(stat("/tmp/cf_fifo", &st) == 0 && S_ISFIFO(st.st_mode),
               "S_ISFIFO on stat");
    unlink("/tmp/cf_fifo");
    return conf_finish();
}
