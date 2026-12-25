/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of mkfifo(1). */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

int main(int argc, char **argv)
{
    mode_t mode = 0666;
    int i = 1;
    int status = 0;

    while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
        if (strcmp(argv[i], "-m") == 0 && i + 1 < argc) {
            mode = (mode_t)strtol(argv[i + 1], NULL, 8);
            i += 2;
        } else if (strcmp(argv[i], "--") == 0) {
            i++;
            break;
        } else {
            fprintf(stderr, "mkfifo: unknown option %s\n", argv[i]);
            return 1;
        }
    }
    if (i >= argc) {
        fprintf(stderr, "mkfifo: missing operand\n");
        return 1;
    }
    for (; i < argc; i++) {
        if (mkfifo(argv[i], mode) != 0) {
            fprintf(stderr, "mkfifo: cannot create %s\n", argv[i]);
            status = 1;
        }
    }
    return status;
}
