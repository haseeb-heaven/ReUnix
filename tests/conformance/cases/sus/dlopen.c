/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <dlfcn.h>

typedef int (*add_fn)(int, int);

int main(void)
{
    void *h;
    add_fn fn;

    h = dlopen("/usr/lib/libutest.so", RTLD_NOW);
    CONF_CHECK(h != NULL, "dlopen /usr/lib/libutest.so");
    if (h == NULL)
        return conf_finish();
    fn = (add_fn)dlsym(h, "utest_add");
    CONF_CHECK(fn != NULL, "dlsym utest_add");
    if (fn != NULL)
        CONF_CHECK(fn(17, 25) == 42, "dlsym symbol executes correctly");
    CONF_CHECK(dlclose(h) == 0, "dlclose");
    return conf_finish();
}
