/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/mman.h>

int main(void)
{
    char *p;

    p = (char *)mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    CONF_CHECK(p != MAP_FAILED, "mmap anonymous page");
    if (p == MAP_FAILED)
        return conf_finish();
    strcpy(p, "conformance");
    CONF_CHECK(strcmp(p, "conformance") == 0, "mmap page stores data");
    CONF_CHECK(munmap(p, 4096) == 0, "munmap page");
    errno = 0;
    CONF_CHECK(munmap((void *)0x1000, 4096) == -1, "munmap invalid range fails");
    return conf_finish();
}
