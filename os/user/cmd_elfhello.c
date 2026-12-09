/* ReUnix project code; not part of original Research Unix V7. */

#include "v7_sys.h"

int main(void)
{
	static const char msg[] = "REUNIX_ELF32_EXEC_OK\n";

	v7_write(1, msg, (int)(sizeof(msg) - 1));
	return 0;
}
