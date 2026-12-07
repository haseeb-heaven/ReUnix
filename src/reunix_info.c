#include <stdio.h>

#include "reunix/version.h"

int main(void)
{
    puts(REUNIX_NAME " foundation — historical " REUNIX_KERNEL_IDENTITY " attribution");
    puts("Desktop and system work derived from historical " REUNIX_LINEAGE);
    puts("Version: " REUNIX_VERSION);
    puts("Architecture: " REUNIX_ARCHITECTURE);
    return 0;
}
