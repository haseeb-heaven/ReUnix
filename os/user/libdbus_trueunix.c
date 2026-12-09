/* ReUnix project code; not part of original Research Unix V7. */
/*
 * True Unix libdbus-1 client library over AF_UNIX (/tmp/dbus-session)
 * talking to /usr/bin/dbus-daemon.
 */

#include <dbus/dbus.h>
#include <errno.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define TU_DBUS_MAX_NAME    32
#define TU_DBUS_MAX_PAYLOAD 128

#define TU_DBUS_TYPE_CALL   1U
#define TU_DBUS_TYPE_RET    2U
#define TU_DBUS_TYPE_ERR    3U
#define TU_DBUS_TYPE_SIG    4U

struct tu_dbus_wire_msg {
    uint32_t total_len;
    uint32_t type;
    uint32_t serial;
    uint32_t reply_serial;
    char sender[TU_DBUS_MAX_NAME];
    char dest[TU_DBUS_MAX_NAME];
    char member[TU_DBUS_MAX_NAME];
    uint32_t payload_len;
    char payload[TU_DBUS_MAX_PAYLOAD];
};

struct DBusConnection {
    int fd;
    dbus_uint32_t next_serial;
    char unique_name[TU_DBUS_MAX_NAME];
};

struct DBusMessage {
    uint8_t type;
    dbus_uint32_t serial;
    dbus_uint32_t reply_serial;
    char dest[TU_DBUS_MAX_NAME];
    char member[TU_DBUS_MAX_NAME];
    char sender[TU_DBUS_MAX_NAME];
    char payload[TU_DBUS_MAX_PAYLOAD];
    uint32_t payload_len;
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

static int send_wire(DBusConnection *conn, DBusMessage *msg, dbus_uint32_t *serial_out)
{
    struct tu_dbus_wire_msg w;

    memset(&w, 0, sizeof(w));
    if (msg->serial == 0)
        msg->serial = conn->next_serial++;
    if (serial_out != NULL)
        *serial_out = msg->serial;

    w.total_len = (uint32_t)sizeof(w);
    w.type = msg->type;
    w.serial = msg->serial;
    w.reply_serial = msg->reply_serial;
    strncpy(w.dest, msg->dest, sizeof(w.dest) - 1U);
    strncpy(w.member, msg->member, sizeof(w.member) - 1U);
    w.payload_len = msg->payload_len;
    if (w.payload_len >= sizeof(w.payload))
        w.payload_len = sizeof(w.payload) - 1U;
    memcpy(w.payload, msg->payload, w.payload_len);
    w.payload[w.payload_len] = '\0';

    return write_all(conn->fd, (const uint8_t *)&w, (uint32_t)sizeof(w));
}

static DBusMessage *recv_wire(DBusConnection *conn, int timeout_ms)
{
    struct tu_dbus_wire_msg w;
    DBusMessage *msg;

    if (read_all_timeout(conn->fd, (uint8_t *)&w, (uint32_t)sizeof(w), timeout_ms) < 0)
        return NULL;
    msg = (DBusMessage *)calloc(1, sizeof(DBusMessage));
    if (msg == NULL)
        return NULL;
    msg->type = (uint8_t)w.type;
    msg->serial = w.serial;
    msg->reply_serial = w.reply_serial;
    strncpy(msg->sender, w.sender, sizeof(msg->sender) - 1U);
    strncpy(msg->dest, w.dest, sizeof(msg->dest) - 1U);
    strncpy(msg->member, w.member, sizeof(msg->member) - 1U);
    msg->payload_len = w.payload_len;
    if (msg->payload_len >= sizeof(msg->payload))
        msg->payload_len = sizeof(msg->payload) - 1U;
    memcpy(msg->payload, w.payload, msg->payload_len);
    msg->payload[msg->payload_len] = '\0';
    return msg;
}

DBusConnection *dbus_bus_get(DBusBusType type, DBusError *error)
{
    const char *sock_path = (type == DBUS_BUS_SYSTEM) ? "/tmp/dbus-system" : "/tmp/dbus-session";
    struct sockaddr_un addr;
    DBusConnection *conn;
    char auth_buf[32];
    char rbuf[64];
    int fd;
    int len;
    int idx = 0;
    struct pollfd pfd;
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
        set_err(error, "org.freedesktop.DBus.Error.NoServer", "connect() failed");
        return NULL;
    }

    auth_buf[0] = '\0';
    memcpy(auth_buf + 1, "AUTH EXTERNAL 30\r\n", 18U);
    len = 19;
    if (write_all(fd, (const uint8_t *)auth_buf, (uint32_t)len) < 0) {
        close(fd);
        set_err(error, "org.freedesktop.DBus.Error.AuthFailed", "AUTH send failed");
        return NULL;
    }

    pfd.fd = fd;
    pfd.events = POLLIN;
    pfd.revents = 0;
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
    strncpy(conn->unique_name, reply->payload, sizeof(conn->unique_name) - 1U);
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
    int res = -1;
    (void)flags;

    dbus_error_init(error);
    msg = dbus_message_new_method_call("org.freedesktop.DBus",
                                       "/org/freedesktop/DBus",
                                       "org.freedesktop.DBus",
                                       "RequestName");
    dbus_message_iter_init_append(msg, &iter);
    dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &name);
    reply = dbus_connection_send_with_reply_and_block(connection, msg, 2000, error);
    dbus_message_unref(msg);
    if (reply == NULL)
        return -1;
    res = atoi(reply->payload);
    dbus_message_unref(reply);
    return res;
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
    res = (strcmp(reply->payload, "1") == 0) ? TRUE : FALSE;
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
    return (send_wire(connection, message, client_serial) == 0) ? TRUE : FALSE;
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
    if (send_wire(connection, message, &ser) < 0) {
        set_err(error, "org.freedesktop.DBus.Error.IOError", "send failed");
        return NULL;
    }
    for (tries = 0; tries < 16; tries++) {
        DBusMessage *reply = recv_wire(connection, to);
        if (reply == NULL) {
            set_err(error, "org.freedesktop.DBus.Error.Timeout", "reply timeout");
            return NULL;
        }
        if (reply->type == TU_DBUS_TYPE_SIG) {
            dbus_message_unref(reply);
            continue;
        }
        if (reply->reply_serial == ser || reply->reply_serial == 0) {
            if (reply->type == TU_DBUS_TYPE_ERR) {
                set_err(error, "org.freedesktop.DBus.Error.Failed",
                        reply->payload[0] ? reply->payload : "remote error");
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
    (void)path;
    (void)iface;
    if (m == NULL)
        return NULL;
    m->type = TU_DBUS_TYPE_CALL;
    if (bus_name)
        strncpy(m->dest, bus_name, sizeof(m->dest) - 1U);
    if (method)
        strncpy(m->member, method, sizeof(m->member) - 1U);
    return m;
}

DBusMessage *dbus_message_new_signal(const char *path,
                                     const char *iface,
                                     const char *name)
{
    DBusMessage *m = (DBusMessage *)calloc(1, sizeof(DBusMessage));
    (void)path;
    (void)iface;
    if (m == NULL)
        return NULL;
    m->type = TU_DBUS_TYPE_SIG;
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
    if (iter == NULL || iter->dummy1 == NULL || value == NULL)
        return FALSE;
    m = (DBusMessage *)iter->dummy1;
    if (type == DBUS_TYPE_STRING && m->payload_len == 0) {
        const char *s = *(const char *const *)value;
        size_t sl = strlen(s);
        if (sl >= sizeof(m->payload))
            sl = sizeof(m->payload) - 1U;
        memcpy(m->payload, s, sl);
        m->payload[sl] = '\0';
        m->payload_len = (uint32_t)sl;
        return TRUE;
    }
    return TRUE;
}

dbus_bool_t dbus_message_get_args(DBusMessage *message, DBusError *error,
                                  int first_arg_type, ...)
{
    va_list ap;
    dbus_error_init(error);
    if (message == NULL)
        return FALSE;
    va_start(ap, first_arg_type);
    if (first_arg_type == DBUS_TYPE_STRING) {
        const char **out = va_arg(ap, const char **);
        *out = message->payload;
    }
    va_end(ap);
    return TRUE;
}
