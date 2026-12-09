/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GLIB_H
#define _TRUEUNIX_GLIB_H

#include <stddef.h>
#include <stdint.h>

typedef int            gboolean;
typedef char           gchar;
typedef unsigned char  guchar;
typedef int            gint;
typedef unsigned int   guint;
typedef int32_t        gint32;
typedef uint32_t       guint32;
typedef size_t         gsize;
typedef int32_t        gssize;
typedef void          *gpointer;
typedef const void    *gconstpointer;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

typedef struct _GList GList;
struct _GList {
    gpointer data;
    GList *next;
    GList *prev;
};

typedef struct _GString {
    gchar *str;
    gsize len;
    gsize allocated_len;
} GString;

typedef struct _GError {
    guint32 domain;
    gint code;
    gchar *message;
} GError;

typedef struct _GMainContext GMainContext;
typedef struct _GMainLoop GMainLoop;
typedef gboolean (*GSourceFunc)(gpointer user_data);

gpointer g_malloc(gsize n_bytes);
gpointer g_malloc0(gsize n_bytes);
gpointer g_realloc(gpointer mem, gsize n_bytes);
void g_free(gpointer mem);

gchar *g_strdup(const gchar *str);
gchar *g_strndup(const gchar *str, gsize n);

GString *g_string_new(const gchar *init);
GString *g_string_append(GString *string, const gchar *val);
gchar *g_string_free(GString *string, gboolean free_segment);

GList *g_list_append(GList *list, gpointer data);
guint g_list_length(GList *list);
void g_list_free(GList *list);

GError *g_error_new_literal(guint32 domain, gint code, const gchar *message);
void g_error_free(GError *error);

GMainContext *g_main_context_default(void);
GMainLoop *g_main_loop_new(GMainContext *context, gboolean is_running);
void g_main_loop_run(GMainLoop *loop);
void g_main_loop_quit(GMainLoop *loop);
void g_main_loop_unref(GMainLoop *loop);

guint g_timeout_add(guint interval_ms, GSourceFunc function, gpointer data);
guint g_idle_add(GSourceFunc function, gpointer data);

#endif
