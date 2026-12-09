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

static int streq(const char *a, const char *b)
{
	int i = 0;
	while (a[i] || b[i]) {
		if (a[i] != b[i])
			return 0;
		i++;
	}
	return 1;
}

static void zero_req(struct v7_sock_req *r)
{
	unsigned int i;
	unsigned char *p = (unsigned char *)r;
	for (i = 0; i < sizeof(*r); i++)
		p[i] = 0;
}

static void copy_path(char *dst, const char *src, unsigned int n)
{
	unsigned int i;
	for (i = 0; i < n; i++)
		dst[i] = src[i];
}

int main(void)
{
	struct v7_sock_req req;
	struct v7_ucred cred;
	int sv[2];
	int pid;
	int st = 0;
	char buf[32];
	int n;
	int srv, cli, conn;
	int d_srv, d_cli;
	static const char sock_path[] = "/tmp/.X11-unix-test";
	static const char dgram_srv[] = "/tmp/.dbus-dgram-srv";
	static const char dgram_cli[] = "/tmp/.dbus-dgram-cli";

	/* 1. SOCK_STREAM socketpair + send/recv + shutdown(SHUT_WR) EOF */
	zero_req(&req);
	req.op = V7_SOCKOP_SOCKETPAIR;
	req.a0 = V7_AF_UNIX;
	req.a1 = V7_SOCK_STREAM;
	req.out_fds = sv;
	if (v7_socketcall(&req) < 0)
		fail("FAIL socketpair");

	pid = v7_fork();
	if (pid < 0)
		fail("FAIL fork 1");
	if (pid == 0) {
		v7_close(sv[0]);
		zero_req(&req);
		req.op = V7_SOCKOP_SEND;
		req.a0 = sv[1];
		req.a1 = 9;
		req.buf = "PING_PAIR";
		if (v7_socketcall(&req) != 9)
			fail("FAIL child send pair");

		zero_req(&req);
		req.op = V7_SOCKOP_RECV;
		req.a0 = sv[1];
		req.a1 = 9;
		req.buf = buf;
		if (v7_socketcall(&req) != 9)
			fail("FAIL child recv pair");
		buf[9] = '\0';
		if (!streq(buf, "PONG_PAIR"))
			fail("FAIL child pong mismatch");

		zero_req(&req);
		req.op = V7_SOCKOP_SHUTDOWN;
		req.a0 = sv[1];
		req.a1 = V7_SHUT_WR;
		if (v7_socketcall(&req) < 0)
			fail("FAIL child shutdown");
		v7_close(sv[1]);
		v7_exit(0);
	}
	v7_close(sv[1]);
	zero_req(&req);
	req.op = V7_SOCKOP_RECV;
	req.a0 = sv[0];
	req.a1 = 9;
	req.buf = buf;
	if (v7_socketcall(&req) != 9)
		fail("FAIL parent recv pair");
	buf[9] = '\0';
	if (!streq(buf, "PING_PAIR"))
		fail("FAIL parent ping mismatch");

	zero_req(&req);
	req.op = V7_SOCKOP_SEND;
	req.a0 = sv[0];
	req.a1 = 9;
	req.buf = "PONG_PAIR";
	if (v7_socketcall(&req) != 9)
		fail("FAIL parent send pair");

	zero_req(&req);
	req.op = V7_SOCKOP_RECV;
	req.a0 = sv[0];
	req.a1 = 9;
	req.buf = buf;
	if (v7_socketcall(&req) != 0)
		fail("FAIL parent eof after shutdown");
	v7_close(sv[0]);
	if (v7_wait(&st) < 0 || st != 0)
		fail("FAIL wait 1");

	/* 2. SOCK_STREAM bind/listen/accept/connect + SO_PEERCRED */
	zero_req(&req);
	req.op = V7_SOCKOP_SOCKET;
	req.a0 = V7_AF_UNIX;
	req.a1 = V7_SOCK_STREAM;
	srv = v7_socketcall(&req);
	if (srv < 0)
		fail("FAIL socket srv");

	zero_req(&req);
	req.op = V7_SOCKOP_BIND;
	req.a0 = srv;
	copy_path(req.path, sock_path, sizeof(sock_path));
	if (v7_socketcall(&req) < 0)
		fail("FAIL bind");

	zero_req(&req);
	req.op = V7_SOCKOP_LISTEN;
	req.a0 = srv;
	req.a1 = 4;
	if (v7_socketcall(&req) < 0)
		fail("FAIL listen");

	pid = v7_fork();
	if (pid < 0)
		fail("FAIL fork 2");
	if (pid == 0) {
		v7_close(srv);
		zero_req(&req);
		req.op = V7_SOCKOP_SOCKET;
		req.a0 = V7_AF_UNIX;
		req.a1 = V7_SOCK_STREAM;
		cli = v7_socketcall(&req);
		if (cli < 0)
			fail("FAIL socket cli");

		zero_req(&req);
		req.op = V7_SOCKOP_CONNECT;
		req.a0 = cli;
		copy_path(req.path, sock_path, sizeof(sock_path));
		if (v7_socketcall(&req) < 0)
			fail("FAIL connect");

		if (v7_write(cli, "HELLO_UNIX_SOCK", 15) != 15)
			fail("FAIL cli write");
		n = v7_read(cli, buf, 13);
		if (n != 13)
			fail("FAIL cli read");
		buf[13] = '\0';
		if (!streq(buf, "ACK_UNIX_SOCK"))
			fail("FAIL cli ack mismatch");
		v7_close(cli);
		v7_exit(0);
	}

	zero_req(&req);
	req.op = V7_SOCKOP_ACCEPT;
	req.a0 = srv;
	conn = v7_socketcall(&req);
	if (conn < 0)
		fail("FAIL accept");

	zero_req(&req);
	req.op = V7_SOCKOP_GETPEERCRED;
	req.a0 = conn;
	req.buf = &cred;
	if (v7_socketcall(&req) < 0)
		fail("FAIL getpeercred");
	if (cred.pid != pid || cred.uid != v7_getuid() || cred.gid != v7_getgid())
		fail("FAIL peercred mismatch");

	n = v7_read(conn, buf, 15);
	if (n != 15)
		fail("FAIL srv read");
	buf[15] = '\0';
	if (!streq(buf, "HELLO_UNIX_SOCK"))
		fail("FAIL srv hello mismatch");
	if (v7_write(conn, "ACK_UNIX_SOCK", 13) != 13)
		fail("FAIL srv write");
	v7_close(conn);
	v7_close(srv);
	if (v7_wait(&st) < 0 || st != 0)
		fail("FAIL wait 2");

	/* 3. SOCK_DGRAM bind/sendto/recvfrom */
	zero_req(&req);
	req.op = V7_SOCKOP_SOCKET;
	req.a0 = V7_AF_UNIX;
	req.a1 = V7_SOCK_DGRAM;
	d_srv = v7_socketcall(&req);
	if (d_srv < 0)
		fail("FAIL dgram srv");

	zero_req(&req);
	req.op = V7_SOCKOP_BIND;
	req.a0 = d_srv;
	copy_path(req.path, dgram_srv, sizeof(dgram_srv));
	if (v7_socketcall(&req) < 0)
		fail("FAIL dgram bind srv");

	zero_req(&req);
	req.op = V7_SOCKOP_SOCKET;
	req.a0 = V7_AF_UNIX;
	req.a1 = V7_SOCK_DGRAM;
	d_cli = v7_socketcall(&req);
	if (d_cli < 0)
		fail("FAIL dgram cli");

	zero_req(&req);
	req.op = V7_SOCKOP_BIND;
	req.a0 = d_cli;
	copy_path(req.path, dgram_cli, sizeof(dgram_cli));
	if (v7_socketcall(&req) < 0)
		fail("FAIL dgram bind cli");

	zero_req(&req);
	req.op = V7_SOCKOP_SENDTO;
	req.a0 = d_cli;
	req.a1 = 10;
	req.buf = "DGRAM_DBUS";
	copy_path(req.path, dgram_srv, sizeof(dgram_srv));
	if (v7_socketcall(&req) != 10)
		fail("FAIL dgram sendto");

	zero_req(&req);
	req.op = V7_SOCKOP_RECVFROM;
	req.a0 = d_srv;
	req.a1 = sizeof(buf) - 1;
	req.buf = buf;
	n = v7_socketcall(&req);
	if (n != 10)
		fail("FAIL dgram recvfrom");
	buf[10] = '\0';
	if (!streq(buf, "DGRAM_DBUS"))
		fail("FAIL dgram payload mismatch");
	if (!streq(req.path, dgram_cli)) {
		fail(req.path[0] ? req.path : "FAIL dgram sender empty");
	}

	v7_close(d_cli);
	v7_close(d_srv);

	v7_write(1, "REUNIX_AF_UNIX_OK\n", 18);
	return 0;
}
