/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Standard <dbus/dbus.h> client test compiled via i386-trueunix-cc and
 * verified against /usr/bin/dbus-daemon in QEMU.
 */

#include <dbus/dbus.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void fail(const char *msg, const DBusError *err)
{
    printf("%s: %s\n", msg, (err && err->message) ? err->message : "");
    _exit(1);
}

int main(void)
{
    DBusError err;
    DBusConnection *conn;
    const char *uniq;
    int r;

    dbus_error_init(&err);
    conn = dbus_bus_get(DBUS_BUS_SESSION, &err);
    if (conn == NULL || dbus_error_is_set(&err))
        fail("FAIL libdbustest dbus_bus_get", &err);

    uniq = dbus_bus_get_unique_name(conn);
    if (uniq == NULL || uniq[0] != ':')
        fail("FAIL libdbustest unique_name", NULL);

    r = dbus_bus_request_name(conn, "org.mate.SessionManager",
                              DBUS_NAME_FLAG_DO_NOT_QUEUE, &err);
    if (r != DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER || dbus_error_is_set(&err))
        fail("FAIL libdbustest request_name", &err);

    if (dbus_bus_name_has_owner(conn, "org.mate.SessionManager", &err) != TRUE)
        fail("FAIL libdbustest name_has_owner", &err);

    if (dbus_bus_name_has_owner(conn, "org.mate.Missing", &err) != FALSE)
        fail("FAIL libdbustest unexpected owner", &err);

    dbus_connection_unref(conn);
    printf("REUNIX_LIBDBUS_OK unique=%s\n", uniq);
    return 0;
}
