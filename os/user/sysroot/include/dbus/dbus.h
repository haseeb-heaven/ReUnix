/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_DBUS_H
#define _TRUEUNIX_DBUS_H

#include <stdint.h>

typedef uint32_t dbus_bool_t;
typedef int32_t  dbus_int32_t;
typedef uint32_t dbus_uint32_t;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

typedef enum {
    DBUS_BUS_SESSION = 0,
    DBUS_BUS_SYSTEM  = 1,
    DBUS_BUS_STARTER = 2
} DBusBusType;

#define DBUS_NAME_FLAG_ALLOW_REPLACEMENT 0x1
#define DBUS_NAME_FLAG_REPLACE_EXISTING  0x2
#define DBUS_NAME_FLAG_DO_NOT_QUEUE      0x4

#define DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER 1
#define DBUS_REQUEST_NAME_REPLY_IN_QUEUE      2
#define DBUS_REQUEST_NAME_REPLY_EXISTS        3
#define DBUS_REQUEST_NAME_REPLY_ALREADY_OWNER 4

#define DBUS_TYPE_INVALID ((int)'\0')
#define DBUS_TYPE_BOOLEAN ((int)'b')
#define DBUS_TYPE_INT32   ((int)'i')
#define DBUS_TYPE_UINT32  ((int)'u')
#define DBUS_TYPE_STRING  ((int)'s')

typedef struct {
    const char *name;
    const char *message;
    unsigned int dummy1 : 1;
    unsigned int dummy2 : 1;
    unsigned int dummy3 : 1;
    unsigned int dummy4 : 1;
    unsigned int dummy5 : 1;
    void *padding1;
} DBusError;

typedef struct DBusConnection DBusConnection;
typedef struct DBusMessage DBusMessage;

typedef struct {
    void *dummy1;
    void *dummy2;
    dbus_uint32_t dummy3;
    int dummy4;
    int dummy5;
    int dummy6;
    int dummy7;
    int dummy8;
    int dummy9;
    int dummy10;
    int dummy11;
    int pad1;
    void *pad2;
    void *pad3;
} DBusMessageIter;

void dbus_error_init(DBusError *error);
void dbus_error_free(DBusError *error);
dbus_bool_t dbus_error_is_set(const DBusError *error);

DBusConnection *dbus_bus_get(DBusBusType type, DBusError *error);
const char *dbus_bus_get_unique_name(DBusConnection *connection);
int dbus_bus_request_name(DBusConnection *connection, const char *name,
                          unsigned int flags, DBusError *error);
dbus_bool_t dbus_bus_name_has_owner(DBusConnection *connection, const char *name,
                                    DBusError *error);

void dbus_connection_flush(DBusConnection *connection);
void dbus_connection_unref(DBusConnection *connection);
dbus_bool_t dbus_connection_send(DBusConnection *connection,
                                 DBusMessage *message,
                                 dbus_uint32_t *client_serial);
DBusMessage *dbus_connection_send_with_reply_and_block(DBusConnection *connection,
                                                       DBusMessage *message,
                                                       int timeout_milliseconds,
                                                       DBusError *error);

DBusMessage *dbus_message_new_method_call(const char *bus_name,
                                          const char *path,
                                          const char *iface,
                                          const char *method);
DBusMessage *dbus_message_new_signal(const char *path,
                                     const char *iface,
                                     const char *name);
void dbus_message_unref(DBusMessage *message);
int dbus_message_get_type(DBusMessage *message);
void dbus_message_iter_init_append(DBusMessage *message, DBusMessageIter *iter);
dbus_bool_t dbus_message_iter_append_basic(DBusMessageIter *iter, int type, const void *value);
dbus_bool_t dbus_message_get_args(DBusMessage *message, DBusError *error,
                                  int first_arg_type, ...);

#endif
