/* ReUnix project code; not part of original Research Unix V7. */
/* Small exec target used to verify argv/envp layout, a.out/ELF loading and
 * signal disposition reset across exec. */

#include "process_util.h"

int main(int argc, char **argv, char **envp)
{
    if (argc >= 2 && t_streq(argv[1], "exit7"))
        v7_exit(7);
    if (argc >= 2 && t_streq(argv[1], "pause")) {
        t_write(1, "PROC_HELPER_PAUSE_OK\n");
        for (;;)
            (void)t_pause();
    }
    if (argc >= 2 && t_streq(argv[1], "readfd")) {
        char buf[128];
        int n = v7_read(3, buf, sizeof(buf));
        if (n <= 0)
            v7_exit(9);
        if (v7_write(1, buf, n) != n)
            v7_exit(10);
        v7_exit(0);
    }
    if (argc == 3 && t_streq(argv[1], "alpha") && t_streq(argv[2], "beta") &&
        envp != NULL && envp[0] != NULL && t_streq(envp[0], "K=V")) {
        t_write(1, "PROC_HELPER_ARGS_OK\n");
        v7_exit(23);
    }
    t_write(2, "PROC_HELPER_BAD_ARGS\n");
    v7_exit(99);
    return 99;
}
