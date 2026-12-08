/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of printenv(1). */

#include <stdio.h>
#include <string.h>

extern char **environ;

int main(int argc, char **argv)
{
    if (environ == NULL) {
        return argc > 1 ? 1 : 0;
    }

    if (argc < 2) {
        for (int i = 0; environ[i] != NULL; i++) {
            puts(environ[i]);
        }
        return 0;
    }

    {
        const char *name = argv[1];
        size_t nlen = strlen(name);
        for (int i = 0; environ[i] != NULL; i++) {
            if (strncmp(environ[i], name, nlen) == 0 && environ[i][nlen] == '=') {
                puts(environ[i] + nlen + 1U);
                return 0;
            }
        }
    }
    return 1;
}
