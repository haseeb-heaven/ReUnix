/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/poweroff - flush filesystems and ask the platform (QEMU PIIX4
 * ACPI PM1a_CNT) to power off. `poweroff -r` resets instead.
 */
#include <stdio.h>
#include <string.h>
#include "v7_sys.h"
#include "reunix/w5_services.h"

int main(int argc, char **argv)
{
    struct w5_req req;
    unsigned int how = W5_POWER_OFF;

    if (argc > 1 && strcmp(argv[1], "-r") == 0)
        how = W5_POWER_RESET;
    memset(&req, 0, sizeof(req));
    req.op = W5_OP_POWER;
    req.a0 = how;
    printf("REUNIX_POWEROFF_REQUESTED how=%s\n", how == W5_POWER_RESET ? "reset" : "off");
    if (v7_w5sys(&req) < 0) {
        printf("poweroff: kernel refused (errno %d)\n", v7_errno);
        return 1;
    }
    return 0;
}
