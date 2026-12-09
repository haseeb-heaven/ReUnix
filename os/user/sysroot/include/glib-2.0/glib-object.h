/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GLIB_OBJECT_H
#define _TRUEUNIX_GLIB_OBJECT_H

#include <glib.h>

typedef gsize GType;
typedef struct _GObject {
    GType g_type;
    guint ref_count;
} GObject;

gpointer g_object_ref(gpointer object);
void g_object_unref(gpointer object);

#endif
