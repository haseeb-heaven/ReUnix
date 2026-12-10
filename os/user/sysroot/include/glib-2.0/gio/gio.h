/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GIO_H
#define _TRUEUNIX_GIO_H

#include <glib-object.h>

G_BEGIN_DECLS

typedef struct _GApplication      GApplication;
typedef struct _GFile             GFile;
typedef struct _GFileInfo         GFileInfo;
typedef struct _GFileMonitor      GFileMonitor;
typedef struct _GFileInputStream  GFileInputStream;
typedef struct _GFileOutputStream GFileOutputStream;
typedef struct _GInputStream      GInputStream;
typedef struct _GOutputStream     GOutputStream;
typedef struct _GSeekable         GSeekable;
typedef struct _GSettings         GSettings;
typedef struct _GSettingsSchema   GSettingsSchema;
typedef struct _GSettingsSchemaSource GSettingsSchemaSource;
typedef struct _GCancellable      GCancellable;
typedef struct _GAsyncResult      GAsyncResult;
typedef struct _GTask             GTask;
typedef struct _GAppInfo          GAppInfo;
typedef struct _GInitable GInitable;
typedef struct _GInitableIface GInitableIface;
typedef void (*GAsyncReadyCallback)(gpointer source_object, gpointer res, gpointer user_data);

struct _GInitableIface {
    GTypeInterface g_iface;
    gboolean (*init)(GInitable *initable, GCancellable *cancellable, GError **error);
};

#define G_TYPE_INITABLE ((GType)100)

typedef struct _GDBusConnection   GDBusConnection;
typedef struct _GAppLaunchContext GAppLaunchContext;

#define G_FILE(o)            ((GFile *)(o))
#define G_INPUT_STREAM(o)    ((GInputStream *)(o))
#define G_OUTPUT_STREAM(o)   ((GOutputStream *)(o))
#define G_SEEKABLE(o)        ((GSeekable *)(o))
#define G_APP_LAUNCH_CONTEXT(o) ((GAppLaunchContext *)(o))
#define G_APP_INFO_CREATE_NONE 0
#define G_IS_SETTINGS(o) ((o) != NULL)

typedef enum {
    G_FILE_TYPE_UNKNOWN = 0,
    G_FILE_TYPE_REGULAR,
    G_FILE_TYPE_DIRECTORY,
    G_FILE_TYPE_SYMBOLIC_LINK,
    G_FILE_TYPE_SPECIAL,
    G_FILE_TYPE_SHORTCUT,
    G_FILE_TYPE_MOUNTABLE
} GFileType;

typedef enum {
    G_FILE_MONITOR_EVENT_CHANGED,
    G_FILE_MONITOR_EVENT_CHANGES_DONE_HINT,
    G_FILE_MONITOR_EVENT_DELETED,
    G_FILE_MONITOR_EVENT_CREATED,
    G_FILE_MONITOR_EVENT_ATTRIBUTE_CHANGED,
    G_FILE_MONITOR_EVENT_PRE_UNMOUNT,
    G_FILE_MONITOR_EVENT_UNMOUNTED,
    G_FILE_MONITOR_EVENT_MOVED,
    G_FILE_MONITOR_EVENT_RENAMED,
    G_FILE_MONITOR_EVENT_MOVED_IN,
    G_FILE_MONITOR_EVENT_MOVED_OUT
} GFileMonitorEvent;

typedef enum {
    G_IO_ERROR_NONE = 0,
    G_IO_ERROR_NOT_FOUND,
    G_IO_ERROR_EXISTS,
    G_IO_ERROR_IS_DIRECTORY,
    G_IO_ERROR_FAILED,
    G_IO_ERROR_CANCELLED,
    G_IO_ERROR_NOT_SUPPORTED,
    G_IO_ERROR_NOT_REGULAR_FILE,
    G_IO_ERROR_NO_SPACE,
    G_IO_ERROR_PERMISSION_DENIED,
    G_IO_ERROR_CLOSED,
    G_IO_ERROR_PENDING
} GIOErrorEnum;

typedef enum {
    G_FILE_QUERY_INFO_NONE = 0,
    G_FILE_QUERY_INFO_NOFOLLOW_SYMLINKS = 1
} GFileQueryInfoFlags;

typedef enum {
    G_FILE_CREATE_NONE = 0,
    G_FILE_CREATE_PRIVATE = 1,
    G_FILE_CREATE_REPLACE_DESTINATION = 2
} GFileCreateFlags;

#define G_IO_ERROR g_io_error_quark()
GQuark g_io_error_quark(void);

#define G_FILE_ATTRIBUTE_STANDARD_TYPE     "standard::type"
#define G_FILE_ATTRIBUTE_STANDARD_NAME     "standard::name"
#define G_FILE_ATTRIBUTE_STANDARD_SIZE     "standard::size"
#define G_FILE_ATTRIBUTE_STANDARD_ICON     "standard::icon"
#define G_FILE_ATTRIBUTE_STANDARD_CONTENT_TYPE "standard::content-type"
#define G_FILE_ATTRIBUTE_TIME_MODIFIED     "time::modified"
#define G_FILE_ATTRIBUTE_TIME_MODIFIED_USEC "time::modified-usec"
#define G_FILE_ATTRIBUTE_ACCESS_CAN_READ   "access::can-read"
#define G_FILE_ATTRIBUTE_ACCESS_CAN_WRITE  "access::can-write"
#define G_FILE_ATTRIBUTE_ACCESS_CAN_EXECUTE "access::can-execute"
#define G_FILE_ATTRIBUTE_UNIX_DEVICE       "unix::device"
#define G_FILE_ATTRIBUTE_PREVIEW_ICON      "preview::icon"

typedef struct _GIcon GIcon;
typedef struct _GLoadableIcon GLoadableIcon;

#define G_IS_LOADABLE_ICON(o) ((o) != NULL)
#define G_LOADABLE_ICON(o)    ((GLoadableIcon *)(o))
GInputStream *g_loadable_icon_load(GLoadableIcon *icon, gint size,
                                  gchar **type, GCancellable *cancellable,
                                  GError **error);

#define G_PRIORITY_HIGH        -100
#define G_PRIORITY_DEFAULT      0
#define G_PRIORITY_HIGH_IDLE    100
#define G_PRIORITY_DEFAULT_IDLE 200
#define G_PRIORITY_LOW          300

#define G_SETTINGS_BIND_DEFAULT       0
#define G_SETTINGS_BIND_GET           1
#define G_SETTINGS_BIND_SET           2

/* ---- GFile ---- */

GFile *g_file_new_for_path(const gchar *path);
GFile *g_file_new_for_uri(const gchar *uri);
GFile *g_file_new_for_commandline_arg(const gchar *arg);
GFile *g_file_dup(GFile *file);
GFile *g_file_get_child(GFile *file, const gchar *name);
GFile *g_file_get_parent(GFile *file);
gchar *g_file_get_path(GFile *file);
gchar *g_file_get_uri(GFile *file);
gchar *g_file_get_basename(GFile *file);
GFileInfo *g_file_query_info(GFile *file, const gchar *attributes,
                             GFileQueryInfoFlags flags, GCancellable *cancellable,
                             GError **error);
GFileInputStream *g_file_read(GFile *file, GCancellable *cancellable, GError **error);
GFileOutputStream *g_file_replace(GFile *file, const gchar *etag, gboolean make_backup,
                                  GFileCreateFlags flags, GCancellable *cancellable,
                                  GError **error);
gboolean g_file_load_contents(GFile *file, GCancellable *cancellable,
                              gchar **contents, gsize *length,
                              gchar **etag_out, GError **error);
gint g_file_open_tmp(const gchar *tmpl, gchar **name_used, GError **error);
GFileMonitor *g_file_monitor_file(GFile *file, gint flags, GCancellable *cancellable,
                                  GError **error);
GFileMonitor *g_file_monitor_directory(GFile *file, gint flags, GCancellable *cancellable,
                                      GError **error);

#define G_FILE_MONITOR_NONE 0
#define G_FILE_MONITOR_WATCH_MOVES 1

void g_file_monitor_cancel(GFileMonitor *monitor);

/* ---- GFileInfo ---- */

GFileType g_file_info_get_file_type(GFileInfo *info);
guint64 g_file_info_get_attribute_uint64(GFileInfo *info, const gchar *attribute);
gpointer g_file_info_get_attribute_object(GFileInfo *info, const gchar *attribute);
gboolean g_file_info_has_attribute(GFileInfo *info, const gchar *attribute);
const gchar *g_file_info_get_attribute_string(GFileInfo *info, const gchar *attribute);
void g_file_info_set_file_type(GFileInfo *info, GFileType type);
void g_file_info_set_attribute_uint64(GFileInfo *info, const gchar *attribute, guint64 value);

/* ---- streams ---- */

gssize g_input_stream_read(GInputStream *stream, void *buffer, gsize count,
                           GCancellable *cancellable, GError **error);
gssize g_output_stream_write(GOutputStream *stream, const void *buffer, gsize count,
                             GCancellable *cancellable, GError **error);
gboolean g_seekable_seek(GSeekable *seekable, gint64 offset, gint type,
                         GCancellable *cancellable, GError **error);

/* ---- GSettings ---- */

GSettings *g_settings_new(const gchar *schema);
GSettings *g_settings_new_full(GSettingsSchema *schema, gpointer backend, const gchar *path);
GSettings *g_settings_new_with_path(const gchar *schema, const gchar *path);
gboolean g_settings_get_boolean(GSettings *settings, const gchar *key);
gchar *g_settings_get_string(GSettings *settings, const gchar *key);
gint g_settings_get_enum(GSettings *settings, const gchar *key);
gchar **g_settings_get_strv(GSettings *settings, const gchar *key);
GVariant *g_settings_get_default_value(GSettings *settings, const gchar *key);
GVariant *g_settings_get_user_value(GSettings *settings, const gchar *key);
gboolean g_settings_set_boolean(GSettings *settings, const gchar *key, gboolean value);
gboolean g_settings_set_string(GSettings *settings, const gchar *key, const gchar *value);
gboolean g_settings_set_enum(GSettings *settings, const gchar *key, gint value);
gboolean g_settings_set_strv(GSettings *settings, const gchar *key, const gchar *const *value);
void g_settings_reset(GSettings *settings, const gchar *key);
void g_settings_revert(GSettings *settings);
void g_settings_delay(GSettings *settings);
void g_settings_apply(GSettings *settings);

GSettingsSchemaSource *g_settings_schema_source_get_default(void);
GSettingsSchema *g_settings_schema_source_lookup(GSettingsSchemaSource *source,
                                                const gchar *schema_id,
                                                gboolean recursive);
void g_settings_schema_unref(GSettingsSchema *schema);
gchar **g_settings_schema_list_keys(GSettingsSchema *schema);

/* ---- GTask ---- */

GTask *g_task_new(gpointer source_object, GCancellable *cancellable,
                  GCallback callback, gpointer callback_data);
gpointer g_task_get_task_data(GTask *task);
void g_task_set_task_data(GTask *task, gpointer task_data, GDestroyNotify task_data_destroy);
GCancellable *g_task_get_cancellable(GTask *task);
void g_task_return_boolean(GTask *task, gboolean result);
void g_task_return_error(GTask *task, GError *error);
void g_task_return_new_error(GTask *task, GQuark domain, gint code, const gchar *format, ...);
gboolean g_task_propagate_boolean(GTask *task, GError **error);

/* ---- application / app info ---- */

gint g_application_run(GApplication *application, int argc, char **argv);
GAppInfo *g_app_info_create_from_commandline(const gchar *commandline,
                                             const gchar *application_name,
                                             gint flags, GError **error);
gboolean g_app_info_launch(GAppInfo *appinfo, gpointer files,
                           GAppLaunchContext *context, GError **error);

gchar *g_content_type_guess(const gchar *filename, const guchar *data,
                            gsize data_size, gboolean *result_uncertain);

gpointer g_initable_new(GType object_type, GCancellable *cancellable, GError **error,
                        const gchar *first_property_name, ...);

G_DEFINE_AUTOPTR_CLEANUP_FUNC(GTask, g_object_unref)

G_END_DECLS

#endif
