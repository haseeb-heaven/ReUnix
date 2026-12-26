/* ReUnix project code; not part of original Research Unix V7. */
/* W3 SVR4.2 ABI probe: ReUnix C11 libc + SVR4 syscall backend on UnixWare 1.0. */

#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("REUNIX_S4_PROBE uid=%d pid=%d\n", (int)getuid(), (int)getpid());
    printf("REUNIX_S4_PROBE_OK\n");
    return 0;
}
