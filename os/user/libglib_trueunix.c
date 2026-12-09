/* ReUnix project code; not part of original Research Unix V7. */
/*
 * True Unix GLib 2.0 / GObject / GIO core runtime library.
 */

#include <glib.h>
#include <glib-object.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>

#define MAX_GLIB_SOURCES 32

struct g_source_entry {
    int used;
    guint id;
    guint interval_ms;
    guint elapsed_ms;
    GSourceFunc fn;
    gpointer data;
};

struct _GMainContext {
    struct g_source_entry sources[MAX_GLIB_SOURCES];
    guint next_id;
};

struct _GMainLoop {
    GMainContext *ctx;
    gboolean running;
};

static GMainContext default_ctx;

gpointer g_malloc(gsize n_bytes)
{
    return (n_bytes > 0) ? malloc(n_bytes) : NULL;
}

gpointer g_malloc0(gsize n_bytes)
{
    return (n_bytes > 0) ? calloc(1, n_bytes) : NULL;
}

gpointer g_realloc(gpointer mem, gsize n_bytes)
{
    return realloc(mem, n_bytes);
}

void g_free(gpointer mem)
{
    free(mem);
}

gchar *g_strdup(const gchar *str)
{
    gsize len;
    gchar *out;
    if (str == NULL)
        return NULL;
    len = strlen(str);
    out = (gchar *)malloc(len + 1U);
    if (out != NULL)
        memcpy(out, str, len + 1U);
    return out;
}

gchar *g_strndup(const gchar *str, gsize n)
{
    gsize len = 0;
    gchar *out;
    if (str == NULL)
        return NULL;
    while (len < n && str[len] != '\0')
        len++;
    out = (gchar *)malloc(len + 1U);
    if (out != NULL) {
        memcpy(out, str, len);
        out[len] = '\0';
    }
    return out;
}

GString *g_string_new(const gchar *init)
{
    GString *s = (GString *)malloc(sizeof(GString));
    gsize len = (init != NULL) ? strlen(init) : 0U;
    gsize cap = len + 32U;
    if (s == NULL)
        return NULL;
    s->str = (gchar *)malloc(cap);
    if (s->str == NULL) {
        free(s);
        return NULL;
    }
    if (len > 0U)
        memcpy(s->str, init, len);
    s->str[len] = '\0';
    s->len = len;
    s->allocated_len = cap;
    return s;
}

GString *g_string_append(GString *string, const gchar *val)
{
    gsize add;
    if (string == NULL || val == NULL)
        return string;
    add = strlen(val);
    if (string->len + add + 1U > string->allocated_len) {
        gsize new_cap = (string->len + add + 32U) * 2U;
        gchar *buf = (gchar *)realloc(string->str, new_cap);
        if (buf == NULL)
            return string;
        string->str = buf;
        string->allocated_len = new_cap;
    }
    memcpy(string->str + string->len, val, add + 1U);
    string->len += add;
    return string;
}

gchar *g_string_free(GString *string, gboolean free_segment)
{
    gchar *ret;
    if (string == NULL)
        return NULL;
    ret = string->str;
    if (free_segment) {
        free(ret);
        ret = NULL;
    }
    free(string);
    return ret;
}

GList *g_list_append(GList *list, gpointer data)
{
    GList *node = (GList *)calloc(1, sizeof(GList));
    GList *cur;
    if (node == NULL)
        return list;
    node->data = data;
    if (list == NULL)
        return node;
    cur = list;
    while (cur->next != NULL)
        cur = cur->next;
    cur->next = node;
    node->prev = cur;
    return list;
}

guint g_list_length(GList *list)
{
    guint n = 0;
    while (list != NULL) {
        n++;
        list = list->next;
    }
    return n;
}

void g_list_free(GList *list)
{
    while (list != NULL) {
        GList *next = list->next;
        free(list);
        list = next;
    }
}

GError *g_error_new_literal(guint32 domain, gint code, const gchar *message)
{
    GError *err = (GError *)malloc(sizeof(GError));
    if (err == NULL)
        return NULL;
    err->domain = domain;
    err->code = code;
    err->message = g_strdup(message);
    return err;
}

void g_error_free(GError *error)
{
    if (error == NULL)
        return;
    free(error->message);
    free(error);
}

gpointer g_object_ref(gpointer object)
{
    GObject *obj = (GObject *)object;
    if (obj != NULL)
        obj->ref_count++;
    return object;
}

void g_object_unref(gpointer object)
{
    GObject *obj = (GObject *)object;
    if (obj != NULL && obj->ref_count > 0)
        obj->ref_count--;
}

GMainContext *g_main_context_default(void)
{
    if (default_ctx.next_id == 0)
        default_ctx.next_id = 1U;
    return &default_ctx;
}

GMainLoop *g_main_loop_new(GMainContext *context, gboolean is_running)
{
    GMainLoop *loop = (GMainLoop *)malloc(sizeof(GMainLoop));
    if (loop == NULL)
        return NULL;
    loop->ctx = context ? context : g_main_context_default();
    loop->running = is_running;
    return loop;
}

static guint add_source(guint interval_ms, GSourceFunc fn, gpointer data)
{
    GMainContext *ctx = g_main_context_default();
    int i;
    for (i = 0; i < MAX_GLIB_SOURCES; i++) {
        if (!ctx->sources[i].used) {
            ctx->sources[i].used = 1;
            ctx->sources[i].id = ctx->next_id++;
            ctx->sources[i].interval_ms = interval_ms;
            ctx->sources[i].elapsed_ms = 0;
            ctx->sources[i].fn = fn;
            ctx->sources[i].data = data;
            return ctx->sources[i].id;
        }
    }
    return 0;
}

guint g_timeout_add(guint interval_ms, GSourceFunc function, gpointer data)
{
    return add_source(interval_ms, function, data);
}

guint g_idle_add(GSourceFunc function, gpointer data)
{
    return add_source(0U, function, data);
}

void g_main_loop_run(GMainLoop *loop)
{
    if (loop == NULL)
        return;
    loop->running = TRUE;
    while (loop->running) {
        int i;
        int had_idle = 0;
        for (i = 0; i < MAX_GLIB_SOURCES && loop->running; i++) {
            struct g_source_entry *s = &loop->ctx->sources[i];
            if (!s->used || s->fn == NULL)
                continue;
            if (s->interval_ms == 0 || s->elapsed_ms >= s->interval_ms) {
                gboolean keep = s->fn(s->data);
                if (!keep)
                    s->used = 0;
                else
                    s->elapsed_ms = 0;
                if (s->interval_ms == 0)
                    had_idle = 1;
            }
        }
        if (!loop->running)
            break;
        if (!had_idle) {
            poll(NULL, 0, 20);
            for (i = 0; i < MAX_GLIB_SOURCES; i++) {
                if (loop->ctx->sources[i].used && loop->ctx->sources[i].interval_ms > 0)
                    loop->ctx->sources[i].elapsed_ms += 20U;
            }
        }
    }
}

void g_main_loop_quit(GMainLoop *loop)
{
    if (loop != NULL)
        loop->running = FALSE;
}

void g_main_loop_unref(GMainLoop *loop)
{
    free(loop);
}
