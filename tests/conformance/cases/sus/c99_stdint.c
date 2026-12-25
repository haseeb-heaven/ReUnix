/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <stdint.h>
#include <limits.h>

int main(void)
{
    int64_t big = 4000000000LL + 7;
    uint32_t u = 0xffffffffU;
    char buf[64];

    CONF_CHECK(sizeof(int32_t) == 4, "int32_t is 32-bit");
    CONF_CHECK(sizeof(int64_t) == 8, "int64_t is 64-bit");
    CONF_CHECK(sizeof(void *) == 4, "IA-32 pointers 32-bit");
    CONF_CHECK(big == 4000000007LL, "long long arithmetic");
    CONF_CHECK(u == 4294967295U, "uint32_t max");
    snprintf(buf, sizeof(buf), "%lld", (long long)big);
    CONF_CHECK(strcmp(buf, "4000000007") == 0, "snprintf long long");
    return conf_finish();
}
