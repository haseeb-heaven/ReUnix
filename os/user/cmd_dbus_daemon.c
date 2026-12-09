/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Offline local D-Bus wire-protocol daemon over AF_UNIX + SO_PEERCRED + poll().
 */

#include "v7_dbus.h"
#include "v7_sys.h"

#define MAX_CLIENTS 12
#define MAX_NAMES   16

enum client_phase {
	PHASE_AUTH_NUL = 0,
	PHASE_AUTH_LINE,
	PHASE_WAIT_BEGIN,
	PHASE_ACTIVE
};

struct dbus_client {
	int used;
	int fd;
	enum client_phase phase;
	struct v7_ucred cred;
	char unique_name[DBUS_MAX_NAME];
	char line_buf[64];
	int line_len;
};

struct dbus_name_entry {
	int used;
	char name[DBUS_MAX_NAME];
	int client_idx;
};

static struct dbus_client clients[MAX_CLIENTS];
static struct dbus_name_entry names[MAX_NAMES];
static uint32_t next_unique_id = 1;
static uint32_t next_serial = 1;
static int running = 1;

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

static int starts_with(const char *s, const char *prefix)
{
	while (*prefix) {
		if (*s != *prefix)
			return 0;
		s++;
		prefix++;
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

static void format_unique_name(char *dst, uint32_t id)
{
	char rev[12];
	int n = 0;
	int idx = 0;

	dst[idx++] = ':';
	dst[idx++] = '1';
	dst[idx++] = '.';
	if (id == 0) {
		rev[n++] = '0';
	} else {
		while (id > 0 && n < 11) {
			rev[n++] = (char)('0' + (id % 10U));
			id /= 10U;
		}
	}
	while (n > 0)
		dst[idx++] = rev[--n];
	dst[idx] = '\0';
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

static void drop_client(int idx)
{
	int i;
	if (!clients[idx].used)
		return;
	v7_close(clients[idx].fd);
	clients[idx].used = 0;
	clients[idx].fd = -1;
	for (i = 0; i < MAX_NAMES; i++) {
		if (names[i].used && names[i].client_idx == idx)
			names[i].used = 0;
	}
}

static int find_client_by_dest(const char *dest)
{
	int i;
	for (i = 0; i < MAX_CLIENTS; i++) {
		if (clients[i].used && clients[i].phase == PHASE_ACTIVE &&
		    streq(clients[i].unique_name, dest))
			return i;
	}
	for (i = 0; i < MAX_NAMES; i++) {
		if (names[i].used && streq(names[i].name, dest)) {
			int ci = names[i].client_idx;
			if (clients[ci].used && clients[ci].phase == PHASE_ACTIVE)
				return ci;
		}
	}
	return -1;
}

static void send_bus_reply(int idx, uint32_t reply_serial, const char *payload)
{
	struct v7_dbus_msg rep;
	uint32_t plen = 0;

	zero_bytes(&rep, sizeof(rep));
	rep.total_len = sizeof(rep);
	rep.type = DBUS_TYPE_METHOD_RETURN;
	rep.serial = next_serial++;
	rep.reply_serial = reply_serial;
	copy_str(rep.sender, "org.freedesktop.DBus", DBUS_MAX_NAME);
	copy_str(rep.dest, clients[idx].unique_name, DBUS_MAX_NAME);
	while (plen + 1 < DBUS_MAX_PAYLOAD && payload[plen] != '\0') {
		rep.payload[plen] = payload[plen];
		plen++;
	}
	rep.payload[plen] = '\0';
	rep.payload_len = plen;
	write_all(clients[idx].fd, &rep, sizeof(rep));
}

static void handle_bus_call(int idx, const struct v7_dbus_msg *msg)
{
	if (streq(msg->member, "Hello")) {
		if (clients[idx].unique_name[0] == '\0')
			format_unique_name(clients[idx].unique_name, next_unique_id++);
		send_bus_reply(idx, msg->serial, clients[idx].unique_name);
		return;
	}
	if (streq(msg->member, "RequestName")) {
		int i;
		int free_slot = -1;
		for (i = 0; i < MAX_NAMES; i++) {
			if (names[i].used && streq(names[i].name, msg->payload)) {
				send_bus_reply(idx, msg->serial,
				    names[i].client_idx == idx ? "1" : "3");
				return;
			}
			if (!names[i].used && free_slot < 0)
				free_slot = i;
		}
		if (free_slot >= 0) {
			names[free_slot].used = 1;
			names[free_slot].client_idx = idx;
			copy_str(names[free_slot].name, msg->payload, DBUS_MAX_NAME);
			send_bus_reply(idx, msg->serial, "1");
		} else {
			send_bus_reply(idx, msg->serial, "0");
		}
		return;
	}
	if (streq(msg->member, "NameHasOwner")) {
		int target = find_client_by_dest(msg->payload);
		send_bus_reply(idx, msg->serial, target >= 0 ? "1" : "0");
		return;
	}
	if (streq(msg->member, "Shutdown")) {
		send_bus_reply(idx, msg->serial, "OK");
		running = 0;
	}
}

static void handle_client_io(int idx)
{
	struct dbus_client *c = &clients[idx];
	char ch;

	if (c->phase == PHASE_AUTH_NUL) {
		if (v7_read(c->fd, &ch, 1) <= 0 || ch != '\0') {
			drop_client(idx);
			return;
		}
		c->phase = PHASE_AUTH_LINE;
		c->line_len = 0;
		return;
	}
	if (c->phase == PHASE_AUTH_LINE || c->phase == PHASE_WAIT_BEGIN) {
		if (v7_read(c->fd, &ch, 1) <= 0) {
			drop_client(idx);
			return;
		}
		if (ch == '\r')
			return;
		if (ch != '\n') {
			if (c->line_len < (int)sizeof(c->line_buf) - 1)
				c->line_buf[c->line_len++] = ch;
			return;
		}
		c->line_buf[c->line_len] = '\0';
		c->line_len = 0;
		if (c->phase == PHASE_AUTH_LINE) {
			if (starts_with(c->line_buf, "AUTH EXTERNAL")) {
				static const char ok[] = "OK 5265556e697844427573303030303031\r\n";
				write_all(c->fd, ok, sizeof(ok) - 1);
				c->phase = PHASE_WAIT_BEGIN;
			} else {
				static const char rej[] = "REJECTED EXTERNAL\r\n";
				write_all(c->fd, rej, sizeof(rej) - 1);
				drop_client(idx);
			}
		} else {
			if (streq(c->line_buf, "BEGIN"))
				c->phase = PHASE_ACTIVE;
			else
				drop_client(idx);
		}
		return;
	}

	{
		struct v7_dbus_msg msg;
		int i;

		if (read_exact(c->fd, &msg, sizeof(msg)) < 0 ||
		    msg.total_len != sizeof(msg)) {
			drop_client(idx);
			return;
		}
		copy_str(msg.sender, c->unique_name, DBUS_MAX_NAME);
		msg.dest[DBUS_MAX_NAME - 1] = '\0';
		msg.member[DBUS_MAX_NAME - 1] = '\0';
		msg.payload[DBUS_MAX_PAYLOAD - 1] = '\0';

		if (streq(msg.dest, "org.freedesktop.DBus")) {
			handle_bus_call(idx, &msg);
		} else if (msg.type == DBUS_TYPE_SIGNAL) {
			for (i = 0; i < MAX_CLIENTS; i++) {
				if (i != idx && clients[i].used &&
				    clients[i].phase == PHASE_ACTIVE)
					write_all(clients[i].fd, &msg, sizeof(msg));
			}
		} else {
			int target = find_client_by_dest(msg.dest);
			if (target >= 0)
				write_all(clients[target].fd, &msg, sizeof(msg));
		}
	}
}

int main(int argc, char **argv)
{
	const char *sock_path = (argc > 1 && argv[1][0] != '\0')
	    ? argv[1] : DBUS_DEFAULT_PATH;
	struct v7_sock_req req;
	struct v7_pollfd pfds[MAX_CLIENTS + 1];
	int srv;
	int i;

	zero_bytes(&req, sizeof(req));
	req.op = V7_SOCKOP_SOCKET;
	req.a0 = V7_AF_UNIX;
	req.a1 = V7_SOCK_STREAM;
	srv = v7_socketcall(&req);
	if (srv < 0)
		return 1;

	zero_bytes(&req, sizeof(req));
	req.op = V7_SOCKOP_BIND;
	req.a0 = srv;
	copy_str(req.path, sock_path, sizeof(req.path));
	if (v7_socketcall(&req) < 0)
		return 1;

	zero_bytes(&req, sizeof(req));
	req.op = V7_SOCKOP_LISTEN;
	req.a0 = srv;
	req.a1 = 8;
	if (v7_socketcall(&req) < 0)
		return 1;

	while (running) {
		int nfds = 0;
		int map_idx[MAX_CLIENTS + 1];

		pfds[nfds].fd = srv;
		pfds[nfds].events = V7_POLLIN;
		pfds[nfds].revents = 0;
		map_idx[nfds] = -1;
		nfds++;

		for (i = 0; i < MAX_CLIENTS; i++) {
			if (clients[i].used) {
				pfds[nfds].fd = clients[i].fd;
				pfds[nfds].events = V7_POLLIN;
				pfds[nfds].revents = 0;
				map_idx[nfds] = i;
				nfds++;
			}
		}

		if (v7_poll(pfds, (uint32_t)nfds, 5000) < 0)
			break;

		for (i = 0; i < nfds; i++) {
			if (pfds[i].revents == 0)
				continue;
			if (map_idx[i] < 0) {
				int cfd;
				int slot = -1;
				int k;

				zero_bytes(&req, sizeof(req));
				req.op = V7_SOCKOP_ACCEPT;
				req.a0 = srv;
				cfd = v7_socketcall(&req);
				if (cfd < 0)
					continue;
				for (k = 0; k < MAX_CLIENTS; k++) {
					if (!clients[k].used) {
						slot = k;
						break;
					}
				}
				if (slot < 0) {
					v7_close(cfd);
					continue;
				}
				zero_bytes(&clients[slot], sizeof(clients[slot]));
				clients[slot].used = 1;
				clients[slot].fd = cfd;
				clients[slot].phase = PHASE_AUTH_NUL;
				zero_bytes(&req, sizeof(req));
				req.op = V7_SOCKOP_GETPEERCRED;
				req.a0 = cfd;
				req.buf = &clients[slot].cred;
				v7_socketcall(&req);
			} else {
				if (pfds[i].revents & (V7_POLLERR | V7_POLLNVAL))
					drop_client(map_idx[i]);
				else if (pfds[i].revents & (V7_POLLIN | V7_POLLHUP))
					handle_client_io(map_idx[i]);
			}
		}
	}

	for (i = 0; i < MAX_CLIENTS; i++)
		drop_client(i);
	v7_close(srv);
	return 0;
}
