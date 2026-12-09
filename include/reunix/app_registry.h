/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#ifndef REUNIX_APP_REGISTRY_H
#define REUNIX_APP_REGISTRY_H

#include <stdbool.h>
#include <stddef.h>

#define REUNIX_MAX_DESKTOP_APPS 32

typedef enum reunix_app_category {
    REUNIX_CAT_SYSTEM = 0,
    REUNIX_CAT_ACCESSORIES = 1,
    REUNIX_CAT_GRAPHICS = 2,
    REUNIX_CAT_OFFICE = 3,
    REUNIX_CAT_UTILITIES = 4,
    REUNIX_CAT_COUNT = 5
} reunix_app_category;

typedef enum reunix_reg_err {
    REUNIX_REG_OK = 0,
    REUNIX_REG_ERR_NULL = -1,
    REUNIX_REG_ERR_DUPLICATE = -2,
    REUNIX_REG_ERR_INVALID_NAME = -3,
    REUNIX_REG_ERR_FULL = -4
} reunix_reg_err;

typedef struct reunix_app_entry {
    const char *id;
    const char *display_name;
    const char *exec_path;
    const char *icon;
    reunix_app_category category;
    const char *description;
    const char *extensions;
    const char *unix_backend;
    bool requires_root;
    bool available;
} reunix_app_entry;

typedef struct reunix_app_registry {
    reunix_app_entry entries[REUNIX_MAX_DESKTOP_APPS];
    size_t count;
} reunix_app_registry;

/** Initialize the unified U-prefixed True Unix desktop application registry. */
void reunix_registry_init(reunix_app_registry *reg);

/** Register an application entry, rejecting duplicates and competing MATE names. */
reunix_reg_err reunix_registry_register(reunix_app_registry *reg,
                                        const reunix_app_entry *entry);

/** Look up an application by unique @id, or NULL if not found. */
const reunix_app_entry *reunix_registry_find(const reunix_app_registry *reg,
                                             const char *id);

/** Find the default handler application matching @ext (e.g. ".txt", ".tar"). */
const reunix_app_entry *reunix_registry_for_extension(const reunix_app_registry *reg,
                                                      const char *ext);

/** Search applications by case-insensitive substring across name, id, and description. */
size_t reunix_registry_search(const reunix_app_registry *reg, const char *query,
                              const reunix_app_entry **out, size_t max_out);

#endif
