/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_FNMATCH_H
#define _TRUEUNIX_FNMATCH_H

#define FNM_PATHNAME 0x01
#define FNM_NOESCAPE 0x02
#define FNM_PERIOD   0x04
#define FNM_FILE_NAME FNM_PATHNAME
#define FNM_NOMATCH  1

int fnmatch(const char *pattern, const char *text, int flags);

#endif
