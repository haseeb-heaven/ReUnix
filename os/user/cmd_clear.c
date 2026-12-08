/* ReUnix project code; not part of original Research Unix V7. */

#include <v7_sys.h>

int
main(int argc, char **argv, char **envp)
{
    static const char clear_sequence[] = "\033[2J\033[H";

    (void)argc;
    (void)argv;
    (void)envp;

    v7_write(1, clear_sequence, sizeof(clear_sequence) - 1U);
    return 0;
}
