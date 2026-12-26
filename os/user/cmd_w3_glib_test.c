/* ReUnix project code; not part of original Research Unix V7. */
/* W3 upstream dependency check: real upstream GLib 2.74.7 + GObject on the V7 guest. */

#include <glib.h>
#include <glib-object.h>
#include <stdio.h>

typedef struct {
    GObject parent_instance;
    int counter;
} W3Probe;

typedef struct {
    GObjectClass parent_class;
} W3ProbeClass;

G_DEFINE_TYPE(W3Probe, w3_probe, G_TYPE_OBJECT)

static void w3_probe_class_init(W3ProbeClass *klass)
{
    (void)klass;
}

static void w3_probe_init(W3Probe *self)
{
    self->counter = 42;
}

int main(void)
{
    GHashTable *table = g_hash_table_new(g_str_hash, g_str_equal);
    gchar *text;
    W3Probe *probe;

    g_hash_table_insert(table, (gpointer)"reunix", (gpointer)"v7");
    text = g_strdup_printf("glib=%u.%u.%u lookup=%s", glib_major_version, glib_minor_version,
                           glib_micro_version, (const char *)g_hash_table_lookup(table, "reunix"));
    printf("REUNIX_W3_GLIB %s\n", text);
    g_free(text);
    g_hash_table_destroy(table);
    printf("REUNIX_W3_GLIB_OK\n");
    fflush(stdout);

    probe = g_object_new(w3_probe_get_type(), NULL);
    printf("REUNIX_W3_GOBJECT type=%s counter=%d\n", G_OBJECT_TYPE_NAME(probe), probe->counter);
    g_object_unref(probe);
    printf("REUNIX_W3_GOBJECT_OK\n");
    return 0;
}
