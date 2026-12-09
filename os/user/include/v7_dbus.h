/* ReUnix project code; not part of original Research Unix V7. */
#ifndef REUNIX_V7_DBUS_H
#define REUNIX_V7_DBUS_H

#include <stdint.h>

#define DBUS_DEFAULT_PATH "/tmp/dbus-session"

#define DBUS_TYPE_METHOD_CALL   1U
#define DBUS_TYPE_METHOD_RETURN 2U
#define DBUS_TYPE_ERROR         3U
#define DBUS_TYPE_SIGNAL        4U

#define DBUS_MAX_NAME    32
#define DBUS_MAX_PAYLOAD 128

struct v7_dbus_msg {
	uint32_t total_len;
	uint32_t type;
	uint32_t serial;
	uint32_t reply_serial;
	char sender[DBUS_MAX_NAME];
	char dest[DBUS_MAX_NAME];
	char member[DBUS_MAX_NAME];
	uint32_t payload_len;
	char payload[DBUS_MAX_PAYLOAD];
};

#endif
