#include <stdio.h>

#include "reunix/version.h"

int main(void)
{
    puts(REUNIX_NAME " foundation — historical " REUNIX_KERNEL_IDENTITY " attribution");
    puts("Research Unix V7 reimplementation foundation");
    puts("Architecture: " REUNIX_ARCHITECTURE);
    return 0;
}

