/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_SHELLUTIL_H
#define MW_SHELLUTIL_H

#include <stddef.h>

#define MW_PATH_MAX 256

/* Join name onto cwd and normalise the result ("." and ".." resolved). */
void mw_path_join(char *out, size_t capacity, const char *cwd, const char *name);

/* Normalise an absolute or relative path in place to an absolute path. */
void mw_path_normalize(char *path, size_t capacity);

/* Final component of a path, or the path itself when it has no slash. */
const char *mw_path_basename(const char *path);

/* Split line into whitespace-separated arguments in place.
 * Returns the argument count, or -1 when more than max_args would result. */
int mw_parse_args(char *line, char **argv, int max_args);

#endif
