/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_CATALOG_H
#define MW_CATALOG_H

#include <stdbool.h>

typedef enum mw_catalog_category {
    MW_CAT_ALL = 0,
    MW_CAT_ACCESSORIES = 1,
    MW_CAT_GRAPHICS = 2,
    MW_CAT_OFFICE = 3,
    MW_CAT_SYSTEM = 4,
    MW_CAT_UTILITIES = 5,
    MW_CAT_COUNT = 6
} mw_catalog_category;

typedef struct mw_catalog_entry {
    const char *id;
    const char *display_name;
    const char *description;
    const char *exec_path;
    const char *launch_cmd;
    const char *icon_id;
    mw_catalog_category category;
    bool is_cli;
    bool available;
} mw_catalog_entry;

int mw_catalog_count(void);
const mw_catalog_entry *mw_catalog_at(int index);
const mw_catalog_entry *mw_catalog_find(const char *id);
const char *mw_catalog_category_name(mw_catalog_category cat);
int mw_catalog_query(int category, const char *query,
                     const mw_catalog_entry **out, int max_out);

#endif
