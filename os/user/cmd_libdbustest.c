/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Verifies libdbus-1 API (sysroot libdbus-1.a) against /usr/bin/dbus-daemon,
 * compiled exclusively with i386-trueunix-cc.
 */

#include <dbus/dbus.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void fail(const char *msg)
{
    write(STDERR_FILENO, msg, strlen(msg));
    write(STDERR_FILENO, "\n", 1);
    _exit(1);
}

int main(void)
{
    DBusError err;
    DBusConnection *conn = NULL;
    pid_t daemon;
    int tries;
    int st = 0;

    daemon = fork();
    if (daemon < 0)
        fail("FAIL fork");
    if (daemon == 0) {
        char *argv[2] = { "/usr/bin/dbus-daemon", NULL };
        char *envp[2] = { "PATH=/usr/bin:/bin", NULL };
        execve("/usr/bin/dbus-daemon", argv, envp);
        fail("FAIL exec dbus-daemon");
    }

    dbus_error_init(&err);
    for (tries = 0; tries < 50 && conn == NULL; tries++) {
        struct pollfd d = { -1, 0, 0 };
        conn = dbus_bus_get(DBUS_BUS_SESSION, &err);
        if (conn == NULL) {
            dbus_error_free(&err);
            poll(&d, 1, 100);
        }
    }
    if (conn == NULL)
        fail("FAIL dbus_bus_get");
    if (dbus_bus_get_unique_name(conn) == NULL)
        fail("FAIL unique name");
    puts("LIBDBUS_CONNECT_OK");

    if (dbus_bus_request_name(conn, "org.mate.Test", 0, &err) !=
        DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER)
        fail("FAIL request_name");
    puts("LIBDBUS_REQUEST_NAME_OK");

    if (!dbus_bus_name_has_owner(conn, "org.mate.Test", &err))
        fail("FAIL has_owner true");
    if (dbus_bus_name_has_owner(conn, "org.mate.Absent", &err))
        fail("FAIL has_owner false");
    puts("LIBDBUS_HAS_OWNER_OK");

    {
        DBusMessage *m = dbus_message_new_method_call("org.freedesktop.DBus",
            "/org/freedesktop/DBus", "org.freedesktop.DBus", "Shutdown");
        DBusMessage *r = dbus_connection_send_with_reply_and_block(conn, m, 2000, &err);
        dbus_message_unref(m);
        if (r == NULL)
            fail("FAIL shutdown call");
        dbus_message_unref(r);
    }
    dbus_connection_unref(conn);
    if (wait(&st) < 0 || st != 0)
        fail("FAIL wait daemon");
    puts("REUNIX_LIBDBUS_OK");
    return 0;
}
