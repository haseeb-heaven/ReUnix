/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of locale(1). */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *env_or(const char *name)
{
    const char *v = getenv(name);
    return (v != NULL && v[0] != '\0') ? v : "C";
}

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    printf("LANG=%s\n", env_or("LANG"));
    printf("LC_CTYPE=\"%s\"\n", env_or("LC_CTYPE"));
    printf("LC_NUMERIC=\"%s\"\n", env_or("LC_NUMERIC"));
    printf("LC_TIME=\"%s\"\n", env_or("LC_TIME"));
    printf("LC_COLLATE=\"%s\"\n", env_or("LC_COLLATE"));
    printf("LC_MONETARY=\"%s\"\n", env_or("LC_MONETARY"));
    printf("LC_MESSAGES=\"%s\"\n", env_or("LC_MESSAGES"));
    printf("LC_ALL=\n");
    return 0;
}
