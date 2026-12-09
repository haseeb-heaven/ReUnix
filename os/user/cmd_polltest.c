/* ReUnix project code; not part of original Research Unix V7. */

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

int main(void)
{
	struct v7_sock_req req;
	struct v7_pollfd pfd[2];
	int sv[2];
	int pid;
	int st = 0;
	int rc;
	char buf[8];
	unsigned int i;
	unsigned char *rp = (unsigned char *)&req;

	for (i = 0; i < sizeof(req); i++)
		rp[i] = 0;
	req.op = V7_SOCKOP_SOCKETPAIR;
	req.a0 = V7_AF_UNIX;
	req.a1 = V7_SOCK_STREAM;
	req.out_fds = sv;
	if (v7_socketcall(&req) < 0)
		fail("FAIL poll socketpair");

	/* 1. 0-timeout poll on empty socketpair */
	pfd[0].fd = sv[0];
	pfd[0].events = V7_POLLIN;
	pfd[0].revents = 0;
	pfd[1].fd = 99;
	pfd[1].events = V7_POLLIN;
	pfd[1].revents = 0;
	rc = v7_poll(pfd, 2, 0);
	if (rc != 1 || pfd[0].revents != 0 || (pfd[1].revents & V7_POLLNVAL) == 0)
		fail("FAIL poll 0-timeout / POLLNVAL");

	/* 2. 100ms timeout poll on empty socketpair */
	pfd[0].fd = sv[0];
	pfd[0].events = V7_POLLIN;
	pfd[0].revents = 0;
	rc = v7_poll(pfd, 1, 100);
	if (rc != 0)
		fail("FAIL poll 100ms timeout");

	/* 3. Cross-process fork write + poll POLLIN wakeup */
	pid = v7_fork();
	if (pid < 0)
		fail("FAIL poll fork");
	if (pid == 0) {
		v7_close(sv[0]);
		v7_write(sv[1], "WAKE", 4);
		v7_close(sv[1]);
		v7_exit(0);
	}
	v7_close(sv[1]);
	pfd[0].fd = sv[0];
	pfd[0].events = V7_POLLIN;
	pfd[0].revents = 0;
	rc = v7_poll(pfd, 1, 2000);
	if (rc != 1 || (pfd[0].revents & V7_POLLIN) == 0)
		fail("FAIL poll wakeup");
	if (v7_read(sv[0], buf, 4) != 4 || buf[0] != 'W' || buf[3] != 'E')
		fail("FAIL poll read");
	v7_close(sv[0]);
	if (v7_wait(&st) < 0 || st != 0)
		fail("FAIL poll wait");

	v7_write(1, "REUNIX_POLL_TEST_OK\n", 20);
	return 0;
}
