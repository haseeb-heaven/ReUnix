/* ReUnix project code; not part of original Research Unix V7. */
/*
 * True Unix libdbus-1 client library implementing the D-Bus 1.0 wire protocol
 * over AF_UNIX (/tmp/dbus-session) against /usr/bin/dbus-daemon.
 */

#include <dbus/dbus.h>
#include <v7_dbus.h>
#include <errno.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>


#define DBUS_MSG_METHOD_CALL 1
#define DBUS_MSG_METHOD_RET  2
#define DBUS_MSG_ERROR       3
#define DBUS_MSG_SIGNAL      4

struct DBusConnection {
    int fd;
    dbus_uint32_t next_serial;
    char unique_name[32];
};

struct DBusMessage {
    uint8_t type;
    dbus_uint32_t serial;
    dbus_uint32_t reply_serial;
    char path[128];
    char iface[128];
    char member[64];
    char dest[64];
    char sender[64];
    char errname[64];
    char sig[32];
    uint8_t body[512];
    uint32_t body_len;
};

static void set_err(DBusError *error, const char *name, const char *msg)
{
    if (error == NULL)
        return;
    error->name = name;
    error->message = msg;
}

void dbus_error_init(DBusError *error)
{
    if (error != NULL)
        memset(error, 0, sizeof(*error));
}

void dbus_error_free(DBusError *error)
{
    dbus_error_init(error);
}

dbus_bool_t dbus_error_is_set(const DBusError *error)
{
    return (error != NULL && error->name != NULL) ? TRUE : FALSE;
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xffU);
    p[1] = (uint8_t)((v >> 8) & 0xffU);
    p[2] = (uint8_t)((v >> 16) & 0xffU);
    p[3] = (uint8_t)((v >> 24) & 0xffU);
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t align4(uint32_t n)
{
    return (n + 3U) & ~3U;
}


static int write_all(int fd, const uint8_t *buf, uint32_t len)
{
    uint32_t off = 0;
    while (off < len) {
        ssize_t n = send(fd, buf + off, len - off, 0);
        if (n <= 0)
            return -1;
        off += (uint32_t)n;
    }
    return 0;
}

static int read_all_timeout(int fd, uint8_t *buf, uint32_t len, int timeout_ms)
{
    uint32_t off = 0;
    while (off < len) {
        struct pollfd pfd;
        ssize_t n;
        pfd.fd = fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        if (poll(&pfd, 1, timeout_ms) <= 0)
            return -1;
        n = recv(fd, buf + off, len - off, 0);
        if (n <= 0)
            return -1;
        off += (uint32_t)n;
    }
    return 0;
}

/*
 * Transport: the offline /usr/bin/dbus-daemon frames each message as a fixed
 * struct v7_dbus_msg (see v7_dbus.h).  This adapter maps the libdbus-1 API
 * subset onto that framing; the first string argument becomes the payload.
 */
static void first_string_arg(const DBusMessage *msg, char *out, uint32_t cap)
{
    out[0] = '\0';
    if (msg->sig[0] == 's' && msg->body_len >= 5U) {
        uint32_t sl = get_u32(msg->body);
        if (sl + 1U < cap && 4U + sl + 1U <= msg->body_len) {
            memcpy(out, msg->body + 4U, sl);
            out[sl] = '\0';
        }
    }
}

static int send_msg(DBusConnection *conn, DBusMessage *msg, dbus_uint32_t *serial_out)
{
    struct v7_dbus_msg w;

    if (msg->serial == 0)
        msg->serial = conn->next_serial++;
    if (serial_out != NULL)
        *serial_out = msg->serial;
    memset(&w, 0, sizeof(w));
    w.total_len = sizeof(w);
    w.type = msg->type;
    w.serial = msg->serial;
    w.reply_serial = msg->reply_serial;
    strncpy(w.dest, msg->dest, sizeof(w.dest) - 1U);
    strncpy(w.member, msg->member, sizeof(w.member) - 1U);
    first_string_arg(msg, w.payload, sizeof(w.payload));
    w.payload_len = (uint32_t)strlen(w.payload);
    return write_all(conn->fd, (const uint8_t *)&w, sizeof(w));
}

static DBusMessage *recv_msg(DBusConnection *conn, int timeout_ms)
{
    struct v7_dbus_msg w;
    DBusMessage *msg;
    uint32_t pl;

    if (read_all_timeout(conn->fd, (uint8_t *)&w, sizeof(w), timeout_ms) < 0)
        return NULL;
    if (w.total_len != sizeof(w))
        return NULL;
    msg = (DBusMessage *)calloc(1, sizeof(DBusMessage));
    if (msg == NULL)
        return NULL;
    msg->type = (uint8_t)w.type;
    msg->serial = w.serial;
    msg->reply_serial = w.reply_serial;
    w.sender[sizeof(w.sender) - 1U] = '\0';
    w.member[sizeof(w.member) - 1U] = '\0';
    w.payload[sizeof(w.payload) - 1U] = '\0';
    strncpy(msg->sender, w.sender, sizeof(msg->sender) - 1U);
    strncpy(msg->member, w.member, sizeof(msg->member) - 1U);
    pl = (uint32_t)strlen(w.payload);
    put_u32(msg->body, pl);
    memcpy(msg->body + 4U, w.payload, pl + 1U);
    msg->body_len = 4U + pl + 1U;
    msg->sig[0] = 's';
    msg->sig[1] = '\0';
    return msg;
}

DBusConnection *dbus_bus_get(DBusBusType type, DBusError *error)
{
    const char *sock_path = (type == DBUS_BUS_SYSTEM) ? "/tmp/dbus-system" : "/tmp/dbus-session";
    struct sockaddr_un addr;
    DBusConnection *conn;
    char auth_buf[64];
    int fd;
    int len;
    DBusMessage *hello;
    DBusMessage *reply;

    dbus_error_init(error);
    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        set_err(error, "org.freedesktop.DBus.Error.Failed", "socket() failed");
        return NULL;
    }
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, sock_path, sizeof(addr.sun_path) - 1U);
    if (connect(fd, (const struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        set_err(error, "org.freedesktop.DBus.Error.NoServer", "connect() to dbus-daemon failed");
        return NULL;
    }

    len = snprintf(auth_buf, sizeof(auth_buf), "%cAUTH EXTERNAL 30\r\n", '\0');
    if (write_all(fd, (const uint8_t *)auth_buf, (uint32_t)len) < 0) {
        close(fd);
        set_err(error, "org.freedesktop.DBus.Error.AuthFailed", "AUTH send failed");
        return NULL;
    }
    /* Read "OK <guid>\r\n" */
    {
        char rbuf[64];
        int idx = 0;
        struct pollfd pfd;
        pfd.fd = fd;
        pfd.events = POLLIN;
        if (poll(&pfd, 1, 2000) <= 0) {
            close(fd);
            set_err(error, "org.freedesktop.DBus.Error.AuthFailed", "AUTH timeout");
            return NULL;
        }
        while (idx < (int)sizeof(rbuf) - 1) {
            ssize_t n = recv(fd, rbuf + idx, 1, 0);
            if (n <= 0)
                break;
            if (rbuf[idx] == '\n') {
                idx++;
                break;
            }
            idx++;
        }
        rbuf[idx] = '\0';
        if (strncmp(rbuf, "OK", 2) != 0) {
            close(fd);
            set_err(error, "org.freedesktop.DBus.Error.AuthFailed", "AUTH rejected");
            return NULL;
        }
    }
    if (write_all(fd, (const uint8_t *)"BEGIN\r\n", 7U) < 0) {
        close(fd);
        set_err(error, "org.freedesktop.DBus.Error.AuthFailed", "BEGIN failed");
        return NULL;
    }

    conn = (DBusConnection *)calloc(1, sizeof(DBusConnection));
    if (conn == NULL) {
        close(fd);
        set_err(error, "org.freedesktop.DBus.Error.NoMemory", "oom");
        return NULL;
    }
    conn->fd = fd;
    conn->next_serial = 1U;

    hello = dbus_message_new_method_call("org.freedesktop.DBus",
                                         "/org/freedesktop/DBus",
                                         "org.freedesktop.DBus",
                                         "Hello");
    reply = dbus_connection_send_with_reply_and_block(conn, hello, 2000, error);
    dbus_message_unref(hello);
    if (reply == NULL) {
        dbus_connection_unref(conn);
        return NULL;
    }
    if (reply->body_len >= 5U) {
        uint32_t sl = get_u32(reply->body);
        if (sl < sizeof(conn->unique_name) && 4U + sl + 1U <= reply->body_len)
            memcpy(conn->unique_name, reply->body + 4U, sl + 1U);
    }
    dbus_message_unref(reply);
    return conn;
}

const char *dbus_bus_get_unique_name(DBusConnection *connection)
{
    return (connection != NULL && connection->unique_name[0]) ? connection->unique_name : NULL;
}

int dbus_bus_request_name(DBusConnection *connection, const char *name,
                          unsigned int flags, DBusError *error)
{
    DBusMessage *msg;
    DBusMessage *reply;
    DBusMessageIter iter;
    dbus_uint32_t uflags = (dbus_uint32_t)flags;
    dbus_uint32_t res = 0;

    dbus_error_init(error);
    msg = dbus_message_new_method_call("org.freedesktop.DBus",
                                       "/org/freedesktop/DBus",
                                       "org.freedesktop.DBus",
                                       "RequestName");
    dbus_message_iter_init_append(msg, &iter);
    dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &name);
    dbus_message_iter_append_basic(&iter, DBUS_TYPE_UINT32, &uflags);
    reply = dbus_connection_send_with_reply_and_block(connection, msg, 2000, error);
    dbus_message_unref(msg);
    if (reply == NULL)
        return -1;
    if (reply->body_len >= 5U)
        res = (dbus_uint32_t)(reply->body[4] - (uint8_t)0x30);
    dbus_message_unref(reply);
    return (int)res;
}

dbus_bool_t dbus_bus_name_has_owner(DBusConnection *connection, const char *name,
                                    DBusError *error)
{
    DBusMessage *msg;
    DBusMessage *reply;
    DBusMessageIter iter;
    dbus_bool_t res = FALSE;

    dbus_error_init(error);
    msg = dbus_message_new_method_call("org.freedesktop.DBus",
                                       "/org/freedesktop/DBus",
                                       "org.freedesktop.DBus",
                                       "NameHasOwner");
    dbus_message_iter_init_append(msg, &iter);
    dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &name);
    reply = dbus_connection_send_with_reply_and_block(connection, msg, 2000, error);
    dbus_message_unref(msg);
    if (reply == NULL)
        return FALSE;
    if (reply->body_len >= 5U)
        res = (reply->body[4] == (uint8_t)0x31) ? TRUE : FALSE;
    dbus_message_unref(reply);
    return res;
}

void dbus_connection_flush(DBusConnection *connection)
{
    (void)connection;
}

void dbus_connection_unref(DBusConnection *connection)
{
    if (connection == NULL)
        return;
    if (connection->fd >= 0)
        close(connection->fd);
    free(connection);
}

dbus_bool_t dbus_connection_send(DBusConnection *connection,
                                 DBusMessage *message,
                                 dbus_uint32_t *client_serial)
{
    if (connection == NULL || message == NULL)
        return FALSE;
    return (send_msg(connection, message, client_serial) == 0) ? TRUE : FALSE;
}

DBusMessage *dbus_connection_send_with_reply_and_block(DBusConnection *connection,
                                                       DBusMessage *message,
                                                       int timeout_milliseconds,
                                                       DBusError *error)
{
    dbus_uint32_t ser = 0;
    int to = (timeout_milliseconds <= 0) ? 2000 : timeout_milliseconds;
    int tries;

    dbus_error_init(error);
    if (connection == NULL || message == NULL) {
        set_err(error, "org.freedesktop.DBus.Error.InvalidArgs", "null connection/message");
        return NULL;
    }
    if (send_msg(connection, message, &ser) < 0) {
        set_err(error, "org.freedesktop.DBus.Error.IOError", "send failed");
        return NULL;
    }
    for (tries = 0; tries < 16; tries++) {
        DBusMessage *reply = recv_msg(connection, to);
        if (reply == NULL) {
            set_err(error, "org.freedesktop.DBus.Error.Timeout", "reply timeout");
            return NULL;
        }
        if (reply->type == DBUS_MSG_SIGNAL) {
            dbus_message_unref(reply);
            continue;
        }
        if (reply->reply_serial == ser || reply->reply_serial == 0) {
            if (reply->type == DBUS_MSG_ERROR) {
                set_err(error, reply->errname[0] ? reply->errname : "org.freedesktop.DBus.Error.Failed",
                        "remote error");
                dbus_message_unref(reply);
                return NULL;
            }
            return reply;
        }
        dbus_message_unref(reply);
    }
    set_err(error, "org.freedesktop.DBus.Error.Timeout", "no matching reply");
    return NULL;
}

DBusMessage *dbus_message_new_method_call(const char *bus_name,
                                          const char *path,
                                          const char *iface,
                                          const char *method)
{
    DBusMessage *m = (DBusMessage *)calloc(1, sizeof(DBusMessage));
    if (m == NULL)
        return NULL;
    m->type = DBUS_MSG_METHOD_CALL;
    if (bus_name)
        strncpy(m->dest, bus_name, sizeof(m->dest) - 1U);
    if (path)
        strncpy(m->path, path, sizeof(m->path) - 1U);
    if (iface)
        strncpy(m->iface, iface, sizeof(m->iface) - 1U);
    if (method)
        strncpy(m->member, method, sizeof(m->member) - 1U);
    return m;
}

DBusMessage *dbus_message_new_signal(const char *path,
                                     const char *iface,
                                     const char *name)
{
    DBusMessage *m = (DBusMessage *)calloc(1, sizeof(DBusMessage));
    if (m == NULL)
        return NULL;
    m->type = DBUS_MSG_SIGNAL;
    if (path)
        strncpy(m->path, path, sizeof(m->path) - 1U);
    if (iface)
        strncpy(m->iface, iface, sizeof(m->iface) - 1U);
    if (name)
        strncpy(m->member, name, sizeof(m->member) - 1U);
    return m;
}

void dbus_message_unref(DBusMessage *message)
{
    free(message);
}

int dbus_message_get_type(DBusMessage *message)
{
    return (message != NULL) ? (int)message->type : 0;
}

void dbus_message_iter_init_append(DBusMessage *message, DBusMessageIter *iter)
{
    if (iter == NULL)
        return;
    memset(iter, 0, sizeof(*iter));
    iter->dummy1 = message;
}

dbus_bool_t dbus_message_iter_append_basic(DBusMessageIter *iter, int type, const void *value)
{
    DBusMessage *m;
    size_t sig_len;

    if (iter == NULL || iter->dummy1 == NULL || value == NULL)
        return FALSE;
    m = (DBusMessage *)iter->dummy1;
    sig_len = strlen(m->sig);
    if (sig_len + 2U > sizeof(m->sig))
        return FALSE;

    if (type == DBUS_TYPE_STRING) {
        const char *s = *(const char *const *)value;
        uint32_t sl = (uint32_t)strlen(s);
        uint32_t pos = align4(m->body_len);
        if (pos + 4U + sl + 1U > sizeof(m->body))
            return FALSE;
        while (m->body_len < pos)
            m->body[m->body_len++] = 0;
        put_u32(m->body + m->body_len, sl);
        m->body_len += 4U;
        memcpy(m->body + m->body_len, s, sl + 1U);
        m->body_len += sl + 1U;
        m->sig[sig_len] = 's';
        m->sig[sig_len + 1U] = '\0';
        return TRUE;
    }
    if (type == DBUS_TYPE_UINT32 || type == DBUS_TYPE_INT32 || type == DBUS_TYPE_BOOLEAN) {
        uint32_t v = *(const uint32_t *)value;
        uint32_t pos = align4(m->body_len);
        if (pos + 4U > sizeof(m->body))
            return FALSE;
        while (m->body_len < pos)
            m->body[m->body_len++] = 0;
        put_u32(m->body + m->body_len, v);
        m->body_len += 4U;
        m->sig[sig_len] = (char)type;
        m->sig[sig_len + 1U] = '\0';
        return TRUE;
    }
    return FALSE;
}

dbus_bool_t dbus_message_get_args(DBusMessage *message, DBusError *error,
                                  int first_arg_type, ...)
{
    va_list ap;
    int t = first_arg_type;
    uint32_t pos = 0;

    dbus_error_init(error);
    if (message == NULL)
        return FALSE;
    va_start(ap, first_arg_type);
    while (t != DBUS_TYPE_INVALID) {
        pos = align4(pos);
        if (t == DBUS_TYPE_STRING) {
            const char **out = va_arg(ap, const char **);
            uint32_t sl;
            if (pos + 4U > message->body_len) {
                va_end(ap);
                return FALSE;
            }
            sl = get_u32(message->body + pos);
            pos += 4U;
            if (pos + sl + 1U > message->body_len) {
                va_end(ap);
                return FALSE;
            }
            *out = (const char *)(message->body + pos);
            pos += sl + 1U;
        } else if (t == DBUS_TYPE_UINT32 || t == DBUS_TYPE_INT32 || t == DBUS_TYPE_BOOLEAN) {
            uint32_t *out = va_arg(ap, uint32_t *);
            if (pos + 4U > message->body_len) {
                va_end(ap);
                return FALSE;
            }
            *out = get_u32(message->body + pos);
            pos += 4U;
        } else {
            va_end(ap);
            return FALSE;
        }
        t = va_arg(ap, int);
    }
    va_end(ap);
    return TRUE;
}
