/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_ATK_H
#define _TRUEUNIX_ATK_H

#include <glib-object.h>

G_BEGIN_DECLS

typedef struct _AtkObject AtkObject;
typedef struct _AtkObjectClass AtkObjectClass;

typedef enum {
    ATK_ROLE_INVALID = 0,
    ATK_ROLE_PUSH_BUTTON = 9,
    ATK_ROLE_COLOR_CHOOSER = 37,
    ATK_ROLE_APPLICATION = 75,
    ATK_ROLE_WINDOW = 69
} AtkRole;

G_END_DECLS

#endif
