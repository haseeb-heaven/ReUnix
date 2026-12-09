/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Dynamically linked IA-32 ELF32 executable with PT_INTERP (/usr/lib/ld.so.1)
 * calling symbols directly from /usr/lib/libutest.so without manual dlopen().
 */

#include "v7_sys.h"

extern int utest_add(int a, int b);
extern int utest_next(void);
extern int utest_call_via_ptr(int a, int b);

static void fail(const char *msg)
{
	int len = 0;
	while (msg[len])
		len++;
	v7_write(2, msg, len);
	v7_write(2, "\n", 1);
	v7_exit(1);
}

int main(void)
{
	if (utest_add(19, 23) != 42)
		fail("FAIL dyntest utest_add");
	if (utest_next() != 15 || utest_next() != 20)
		fail("FAIL dyntest utest_next");
	if (utest_call_via_ptr(30, 12) != 42)
		fail("FAIL dyntest utest_call_via_ptr");

	v7_write(1, "REUNIX_PT_INTERP_OK\n", 20);
	return 0;
}
