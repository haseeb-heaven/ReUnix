/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Multi-client offline D-Bus test: launches /usr/bin/dbus-daemon and verifies
 * SASL AUTH EXTERNAL (SO_PEERCRED), Hello, RequestName, NameHasOwner, and
 * cross-process METHOD_CALL / METHOD_RETURN routing without networking.
 */

#include "v7_dbus.h"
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

static void zero_bytes(void *p, uint32_t n)
{
	uint8_t *b = (uint8_t *)p;
	uint32_t i;
	for (i = 0; i < n; i++)
		b[i] = 0;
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

static void copy_str(char *dst, const char *src, uint32_t max_len)
{
	uint32_t i = 0;
	while (i + 1 < max_len && src[i] != '\0') {
		dst[i] = src[i];
		i++;
	}
	dst[i] = '\0';
}

static int write_all(int fd, const void *buf, uint32_t len)
{
	uint32_t off = 0;
	while (off < len) {
		int w = v7_write(fd, (const uint8_t *)buf + off, len - off);
		if (w <= 0)
			return -1;
		off += (uint32_t)w;
	}
	return 0;
}

static int read_exact(int fd, void *buf, uint32_t len)
{
	uint32_t off = 0;
	while (off < len) {
		int r = v7_read(fd, (uint8_t *)buf + off, len - off);
		if (r <= 0)
			return -1;
		off += (uint32_t)r;
	}
	return 0;
}

static int dbus_connect_and_auth(const char *path)
{
	struct v7_sock_req req;
	int fd;
	int tries;
	char line[64];
	int pos = 0;
	char ch;
	static const char auth[] = "\0AUTH EXTERNAL\r\n";
	static const char begin[] = "BEGIN\r\n";

	zero_bytes(&req, sizeof(req));
	req.op = V7_SOCKOP_SOCKET;
	req.a0 = V7_AF_UNIX;
	req.a1 = V7_SOCK_STREAM;
	fd = v7_socketcall(&req);
	if (fd < 0)
		return -1;

	for (tries = 0; tries < 50; tries++) {
		struct v7_pollfd dummy;
		zero_bytes(&req, sizeof(req));
		req.op = V7_SOCKOP_CONNECT;
		req.a0 = fd;
		copy_str(req.path, path, sizeof(req.path));
		if (v7_socketcall(&req) == 0)
			break;
		dummy.fd = -1;
		dummy.events = 0;
		dummy.revents = 0;
		v7_poll(&dummy, 1, 50);
	}
	if (tries == 50) {
		v7_close(fd);
		return -1;
	}

	if (write_all(fd, auth, (uint32_t)(sizeof(auth) - 1)) < 0) {
		v7_close(fd);
		return -1;
	}
	while (pos < (int)sizeof(line) - 1) {
		if (v7_read(fd, &ch, 1) <= 0) {
			v7_close(fd);
			return -1;
		}
		if (ch == '\n')
			break;
		line[pos++] = ch;
	}
	line[pos] = '\0';
	if (line[0] != 'O' || line[1] != 'K') {
		v7_close(fd);
		return -1;
	}
	if (write_all(fd, begin, (uint32_t)(sizeof(begin) - 1)) < 0) {
		v7_close(fd);
		return -1;
	}
	return fd;
}

static void dbus_call(int fd, uint32_t serial, const char *dest,
    const char *member, const char *payload, struct v7_dbus_msg *reply)
{
	struct v7_dbus_msg msg;
	uint32_t plen = 0;

	zero_bytes(&msg, sizeof(msg));
	msg.total_len = sizeof(msg);
	msg.type = DBUS_TYPE_METHOD_CALL;
	msg.serial = serial;
	copy_str(msg.dest, dest, DBUS_MAX_NAME);
	copy_str(msg.member, member, DBUS_MAX_NAME);
	while (plen + 1 < DBUS_MAX_PAYLOAD && payload[plen] != '\0') {
		msg.payload[plen] = payload[plen];
		plen++;
	}
	msg.payload[plen] = '\0';
	msg.payload_len = plen;

	if (write_all(fd, &msg, sizeof(msg)) < 0)
		fail("FAIL dbus write_all");
	if (read_exact(fd, reply, sizeof(*reply)) < 0)
		fail("FAIL dbus read_exact");
}

int main(void)
{
	int pid_daemon;
	int pid_owner;
	int st = 0;
	int fd;
	int tries;
	struct v7_dbus_msg msg;
	struct v7_dbus_msg rep;

	pid_daemon = v7_fork();
	if (pid_daemon < 0)
		fail("FAIL fork daemon");
	if (pid_daemon == 0) {
		char *argv[2];
		char *envp[2];
		argv[0] = "/usr/bin/dbus-daemon";
		argv[1] = 0;
		envp[0] = "PATH=/usr/bin:/bin";
		envp[1] = 0;
		v7_execve("/usr/bin/dbus-daemon", argv, envp);
		fail("FAIL exec dbus-daemon");
	}

	pid_owner = v7_fork();
	if (pid_owner < 0)
		fail("FAIL fork owner");
	if (pid_owner == 0) {
		int ofd = dbus_connect_and_auth(DBUS_DEFAULT_PATH);
		if (ofd < 0)
			fail("FAIL owner connect");
		dbus_call(ofd, 1, "org.freedesktop.DBus", "Hello", "", &rep);
		dbus_call(ofd, 2, "org.freedesktop.DBus", "RequestName",
		    "org.mate.SessionManager", &rep);
		if (!streq(rep.payload, "1"))
			fail("FAIL owner RequestName");
		v7_write(1, "DBUS_OWNER_REG_OK\n", 18);

		if (read_exact(ofd, &msg, sizeof(msg)) < 0)
			fail("FAIL owner read call");
		if (!streq(msg.member, "GetSessionState"))
			fail("FAIL owner unexpected member");

		zero_bytes(&rep, sizeof(rep));
		rep.total_len = sizeof(rep);
		rep.type = DBUS_TYPE_METHOD_RETURN;
		rep.serial = 10;
		rep.reply_serial = msg.serial;
		copy_str(rep.dest, msg.sender, DBUS_MAX_NAME);
		copy_str(rep.payload, "RUNNING", DBUS_MAX_PAYLOAD);
		rep.payload_len = 7;
		if (write_all(ofd, &rep, sizeof(rep)) < 0)
			fail("FAIL owner reply");
		v7_close(ofd);
		v7_exit(0);
	}

	fd = dbus_connect_and_auth(DBUS_DEFAULT_PATH);
	if (fd < 0)
		fail("FAIL client connect");
	v7_write(1, "DBUS_CLIENT_AUTH_OK\n", 20);
	dbus_call(fd, 1, "org.freedesktop.DBus", "Hello", "", &rep);

	for (tries = 0; tries < 50; tries++) {
		struct v7_pollfd dummy;
		dbus_call(fd, (uint32_t)(2 + tries), "org.freedesktop.DBus",
		    "NameHasOwner", "org.mate.SessionManager", &rep);
		if (streq(rep.payload, "1"))
			break;
		dummy.fd = -1;
		dummy.events = 0;
		dummy.revents = 0;
		v7_poll(&dummy, 1, 50);
	}
	if (tries == 50)
		fail("FAIL NameHasOwner timeout");
	v7_write(1, "DBUS_HAS_OWNER_OK\n", 18);

	dbus_call(fd, 100, "org.mate.SessionManager", "GetSessionState", "", &rep);
	if (!streq(rep.payload, "RUNNING"))
		fail("FAIL client GetSessionState reply");
	v7_write(1, "DBUS_CALL_OK\n", 13);

	dbus_call(fd, 101, "org.freedesktop.DBus", "Shutdown", "", &rep);
	v7_close(fd);

	if (v7_wait(&st) < 0 || st != 0)
		fail("FAIL wait child 1");
	if (v7_wait(&st) < 0 || st != 0)
		fail("FAIL wait child 2");

	v7_write(1, "REUNIX_DBUS_IPC_OK\n", 19);
	return 0;
}
