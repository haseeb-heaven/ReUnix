/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GI18N_LIB_H
#define _TRUEUNIX_GI18N_LIB_H

#include <glib.h>
#include <libintl.h>

#define _(String) (String)
#define N_(String) (String)
#define C_(Context, String) (String)
#define Q_(String) g_strip_context((String), (String))

#endif
