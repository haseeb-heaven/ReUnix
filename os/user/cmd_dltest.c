/* ReUnix project code; not part of original Research Unix V7. */

#include "v7_dl.h"
#include "v7_sys.h"

static void fail(const char *msg)
{
	int len = 0;
	while (msg[len])
		len++;
	v7_write(2, msg, len);
	v7_write(2, "\n", 1);
	v7_exit(1);
}

typedef int (*add_fn_t)(int, int);
typedef int (*next_fn_t)(void);

int main(void)
{
	void *h;
	add_fn_t fn_add;
	next_fn_t fn_next;
	add_fn_t fn_ptr_call;

	h = v7_dlopen("/usr/lib/libutest.so");
	if (!h)
		fail("FAIL v7_dlopen");

	fn_add = (add_fn_t)v7_dlsym(h, "utest_add");
	fn_next = (next_fn_t)v7_dlsym(h, "utest_next");
	fn_ptr_call = (add_fn_t)v7_dlsym(h, "utest_call_via_ptr");
	if (!fn_add || !fn_next || !fn_ptr_call)
		fail("FAIL v7_dlsym");

	if (fn_add(19, 23) != 42)
		fail("FAIL utest_add");
	if (fn_next() != 15 || fn_next() != 20)
		fail("FAIL utest_next");
	if (fn_ptr_call(30, 12) != 42)
		fail("FAIL utest_call_via_ptr");

	if (v7_dlclose(h) != 0)
		fail("FAIL v7_dlclose");

	v7_write(1, "REUNIX_ELF_DLOPEN_OK\n", 21);
	return 0;
}
