/* ReUnix project code; not part of original Research Unix V7. */

int utest_add(int a, int b)
{
	return a + b;
}

static int counter = 10;

int utest_next(void)
{
	counter += 5;
	return counter;
}

int (*utest_fn_ptr)(int, int) = utest_add;

int utest_call_via_ptr(int a, int b)
{
	return utest_fn_ptr(a, b);
}
