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

static int contains_str(const char *hay, int hlen, const char *needle)
{
	int i, j;

	for (i = 0; i < hlen; i++) {
		j = 0;
		while (needle[j] && (i + j) < hlen && hay[i + j] == needle[j])
			j++;
		if (needle[j] == '\0')
			return 1;
	}
	return 0;
}

int main(void)
{
	int master;
	int slave;
	int sync_pfd[2];
	int pid;
	int st = 0;
	struct v7_winsize ws_set;
	struct v7_winsize ws_get;
	struct v7_pollfd pfd;
	char out[256];
	char sync_ch;
	int total = 0;
	static const char cmd[] = "echo REUNIX_PTY_SH_OK\nexit\n";

	master = v7_open("/dev/ptym0", 2);
	if (master < 0)
		fail("FAIL open /dev/ptym0");

	ws_set.ws_row = 30;
	ws_set.ws_col = 100;
	ws_set.ws_xpixel = 800;
	ws_set.ws_ypixel = 600;
	if (v7_ioctl(master, V7_TIOCSWINSZ, &ws_set) < 0)
		fail("FAIL TIOCSWINSZ");
	if (v7_ioctl(master, V7_TIOCGWINSZ, &ws_get) < 0)
		fail("FAIL TIOCGWINSZ");
	if (ws_get.ws_row != 30 || ws_get.ws_col != 100)
		fail("FAIL winsize mismatch");

	if (v7_pipe(sync_pfd) < 0)
		fail("FAIL pty sync pipe");

	pid = v7_fork();
	if (pid < 0)
		fail("FAIL pty fork");
	if (pid == 0) {
		char *argv[2];
		char *envp[2];

		v7_close(master);
		v7_close(sync_pfd[0]);
		slave = v7_open("/dev/ptys0", 2);
		if (slave < 0)
			fail("FAIL open /dev/ptys0");
		v7_write(sync_pfd[1], "R", 1);
		v7_close(sync_pfd[1]);
		v7_close(0);
		v7_close(1);
		v7_close(2);
		v7_dup(slave);
		v7_dup(slave);
		v7_dup(slave);
		if (slave > 2)
			v7_close(slave);
		argv[0] = "/bin/sh";
		argv[1] = 0;
		envp[0] = "PATH=/usr/bin:/bin";
		envp[1] = 0;
		v7_execve("/bin/sh", argv, envp);
		fail("FAIL exec /bin/sh");
	}

	v7_close(sync_pfd[1]);
	if (v7_read(sync_pfd[0], &sync_ch, 1) != 1)
		fail("FAIL pty sync read");
	v7_close(sync_pfd[0]);

	if (v7_write(master, cmd, (int)(sizeof(cmd) - 1)) != (int)(sizeof(cmd) - 1))
		fail("FAIL write to ptym0");

	while (total < (int)sizeof(out) - 1) {
		int rc;
		int n;

		pfd.fd = master;
		pfd.events = V7_POLLIN;
		pfd.revents = 0;
		rc = v7_poll(&pfd, 1, 2000);
		if (rc <= 0)
			break;
		n = v7_read(master, out + total, (int)sizeof(out) - 1 - total);
		if (n <= 0)
			break;
		total += n;
		if (contains_str(out, total, "REUNIX_PTY_SH_OK"))
			break;
	}

	v7_close(master);
	if (v7_wait(&st) < 0)
		fail("FAIL pty wait");
	if (!contains_str(out, total, "REUNIX_PTY_SH_OK"))
		fail("FAIL missing sh output over pty");

	v7_write(1, "REUNIX_PTY_TEST_OK\n", 19);
	return 0;
}
