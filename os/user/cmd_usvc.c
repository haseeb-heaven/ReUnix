/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Native True Unix service supervisor (/usr/bin/usvc).
 * Inspired by OpenIndiana SMF without illumos kernel dependencies.
 */

#include "v7_sys.h"

static void put_str(int fd, const char *s)
{
	int len = 0;
	while (s[len])
		len++;
	v7_write(fd, s, len);
}

static int streq(const char *a, const char *b)
{
	while (*a || *b) {
		if (*a != *b)
			return 0;
		a++;
		b++;
	}
	return 1;
}

static void build_pid_path(char *dst, const char *svc, int max_len)
{
	static const char prefix[] = "/tmp/usvc.";
	static const char suffix[] = ".pid";
	int i = 0;
	int j = 0;

	while (prefix[j] && i + 1 < max_len)
		dst[i++] = prefix[j++];
	j = 0;
	while (svc[j] && i + 5 < max_len)
		dst[i++] = svc[j++];
	j = 0;
	while (suffix[j] && i + 1 < max_len)
		dst[i++] = suffix[j++];
	dst[i] = '\0';
}

static void format_int(char *dst, int val)
{
	char rev[16];
	int n = 0;
	int i = 0;

	if (val == 0) {
		dst[0] = '0';
		dst[1] = '\0';
		return;
	}
	while (val > 0 && n < 15) {
		rev[n++] = (char)('0' + (val % 10));
		val /= 10;
	}
	while (n > 0)
		dst[i++] = rev[--n];
	dst[i] = '\0';
}

static int parse_int(const char *s)
{
	int val = 0;
	int i = 0;
	while (s[i] >= '0' && s[i] <= '9') {
		val = val * 10 + (s[i] - '0');
		i++;
	}
	return val;
}

int main(int argc, char **argv)
{
	char pid_path[64];

	if (argc < 3) {
		put_str(2, "usage: usvc <run|status|stop> <service> [exec_path]\n");
		return 1;
	}
	build_pid_path(pid_path, argv[2], (int)sizeof(pid_path));

	if (streq(argv[1], "run")) {
		int pid;
		int fd;
		int st = 0;
		char pbuf[16];
		int plen = 0;

		if (argc < 4) {
			put_str(2, "usage: usvc run <service> <exec_path>\n");
			return 1;
		}
		pid = v7_fork();
		if (pid < 0)
			return 1;
		if (pid == 0) {
			char *cargv[2];
			char *cenvp[2];
			cargv[0] = argv[3];
			cargv[1] = 0;
			cenvp[0] = "PATH=/usr/bin:/bin";
			cenvp[1] = 0;
			v7_execve(argv[3], cargv, cenvp);
			v7_exit(127);
		}
		format_int(pbuf, pid);
		while (pbuf[plen])
			plen++;
		pbuf[plen++] = '\n';
		fd = v7_creat(pid_path, 0644);
		if (fd >= 0) {
			v7_write(fd, pbuf, plen);
			v7_close(fd);
		}
		put_str(1, "USVC_STARTED ");
		put_str(1, argv[2]);
		put_str(1, "\n");
		if (v7_wait(&st) < 0)
			return 1;
		v7_unlink(pid_path);
		put_str(1, "USVC_EXITED ");
		put_str(1, argv[2]);
		put_str(1, "\n");
		return (st == 0) ? 0 : 1;
	}

	if (streq(argv[1], "status") || streq(argv[1], "stop")) {
		int fd = v7_open(pid_path, 0);
		char buf[16];
		int n;
		int pid;

		if (fd < 0) {
			put_str(1, "USVC_STOPPED ");
			put_str(1, argv[2]);
			put_str(1, "\n");
			return 1;
		}
		n = v7_read(fd, buf, sizeof(buf) - 1);
		v7_close(fd);
		if (n <= 0)
			return 1;
		buf[n] = '\0';
		pid = parse_int(buf);
		if (streq(argv[1], "stop")) {
			v7_kill(pid, 15);
			v7_unlink(pid_path);
			put_str(1, "USVC_STOPPED ");
			put_str(1, argv[2]);
			put_str(1, "\n");
			return 0;
		}
		if (v7_kill(pid, 0) == 0) {
			put_str(1, "USVC_RUNNING ");
			put_str(1, argv[2]);
			put_str(1, "\n");
			return 0;
		}
		put_str(1, "USVC_DEAD ");
		put_str(1, argv[2]);
		put_str(1, "\n");
		return 1;
	}

	put_str(2, "usvc: unknown subcommand\n");
	return 1;
}
