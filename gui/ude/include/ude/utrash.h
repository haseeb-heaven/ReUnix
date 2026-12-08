/* ReUnix project code; not part of original Research Unix V7. */

#ifndef UDE_UTRASH_H
#define UDE_UTRASH_H

#include <stdbool.h>
#include <stddef.h>

/* Trash metadata: records where a trashed entry came from so it can be
 * restored to its original location with conflict detection. */

bool utrash_record(const char *trash_dir, const char *name, const char *original_path,
                   char *error, size_t error_capacity);
bool utrash_lookup(const char *trash_dir, const char *name, char *original_path, size_t capacity);
bool utrash_forget(const char *trash_dir, const char *name);
bool utrash_restore(const char *trash_dir, const char *name, const char *fallback_dir,
                    char *error, size_t error_capacity);

#endif
